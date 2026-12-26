/* The beginning of a battle: everything the battle keeps is set to its first values, and the party's figures
   are worked out from what they wear. */
#include "ct.h"

enum {
    PARTY = 3,
    ENEMIES = 8,
    FIGHTERS = 11,
    NOBODY = 0xFF,
    FIST_FIGHTER = 5,         /* the character who fights with bare hands */
    LOOT_RECORD = 7,
    MOST_DEFENCE = 0xFF
};

static bool multiply(u16 a, u16 b, bool carry)
{
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, b);
    return BattleMultiply(carry).c;
}

static void fill(u32 first, u16 count, u8 value)
{
    u16 i;
    for (i = 0; i < count; i++) {
        wr8(first + i, value);
    }
}

/* The weapon of the character who fights with bare hands goes by her level. */
static void bare_hands(u32 character, u32 level, u32 weapon)
{
    if (rd8(character) == FIST_FIGHTER) {
        u8 number = BattleBareHandsWeapon(rd8(level), true);
        wr8(weapon, number);
    }
}

/* Lists who of the party is there. */
static void list_party(void)
{
    u16 i;

    wr8(party_counted, 0);
    for (i = 0; i < PARTY; i++) {
        wr8(who_stands + i, NOBODY);
        wr8(who_takes_part + i, NOBODY);
        if (rd8(member_sits_out + i) == 0) {
            u8 character = rd8(party_members + i);
            if (!(character & 0x80)) {
                wr8(who_stands + i, character);
                wr8(who_takes_part + i, character);
                inc8(party_counted);
            }
        }
    }
}

/* Makes the three lists of a member's commands. */
static void list_commands(void)
{
    BattleListSingleTechs();
    BattleListDoubleTechs();
    BattleListTripleTechs();
}

/* Copies the records of one kind of equipment into the party's records. */
static void copy_equipment(u8 worn, u8 to, u8 bytes)
{
    wr8(battle_work_item, worn);
    wr8(battle_work_second, to);
    wr8(battle_work_third, bytes);
    BattleCopyPieceData();
}

/* Sets the battle's own lists and counters to nothing. */
static void clear_lists(void)
{
    u16 i;

    fill(member_menu_entries, 0x12, 0);
    wr8(member_ready, 0);
    wr8(member_ready + 1, 0);
    wr8(member_ready + 2, 0);
    wr8(targets_left, 0);
    fill(turn_targets, 12, NOBODY);
    (void)BattleClearShownResults();
    wr8(script_place_kept, 0);
    wr16(turn_spare_1, 0);
    wr16(turn_spare_2, 0);
    wr16(turn_spare_3, 0);
    wr16(timer_bit, 0);
    wr16(timers_run_out, 0);
    fill(state_countdowns, 0x011E, 0);
    for (i = 0; i < FIGHTERS; i++) {
        wr8(fighter_order_drawn + i, 0xFF);
        wr8(script_places + i, 0xFF);
        wr8(timer_next_fighter + i, 0);
        wr8(usual_turn_waits + i, 0xFF);
        wr8(turn_waits + i, 0xFF);
    }
    for (; i < 13; i++) {
        wr8(timer_next_fighter + i, 0);
    }
}

/* Works out a member's defence and the strength of his weapon's blow from his figures and what he wears. */
static void member_strength(u16 index)
{
    u16 member = rd16(fighter_record_places + index);
    u16 sum;
    u16 place;
    u8 effect;
    u8 character;
    bool carry;

    wr16(battle_work_sixth, member);
    wr16(battle_factor_or_dividend, 0);
    wr16(battle_factor_or_divisor, 0);
    wr16(battle_product_or_quotient, 0);
    wr8(battle_factor_or_dividend, rd8(record_stamina + member));
    wr8(battle_factor_or_divisor, rd8(record_armour_defence + member));
    sum = rd8(record_helmet_defence + member);
    sum = (u16)(sum + rd16(battle_factor_or_dividend));
    sum = (u16)(sum + rd16(battle_factor_or_divisor));
    carry = sum >= MOST_DEFENCE;
    if (carry) {
        sum = MOST_DEFENCE;
    }
    wr8(record_defence + member, LO(sum));

    if (rd8(record_accessory_switches + member) & 0x40) {
        effect = rd8(record_accessory_effect + member);
        if (effect != 0) {
            wr16(battle_work_first, member);
            wr16(battle_work_table, VER(0x29D7, 0x2694));
            carry = BattleRaiseFigures(effect);
            (void)rd16(battle_work_first);
        }
    }

    member = rd16(battle_work_sixth);
    (void)multiply(rd8(record_weapon + member), 6, carry);
    (void)rd16(battle_product_or_quotient);
    place = rd16(battle_work_fifth) >> 1;
    wr16(battle_factor_or_dividend, 0);
    wr16(battle_factor_or_divisor, 0);
    character = rd8(who_stands + place);
    member = rd16(battle_work_sixth);
    if (character == 1 || character == 2) {
        wr8(battle_factor_or_dividend, rd8(target_spread_or_accuracy + member));
    } else {
        wr8(battle_factor_or_dividend, rd8(record_strength + member));
    }
    wr8(battle_factor_or_divisor, rd8(battle_data_bank + member));
    sum = rd16(battle_factor_or_dividend);
    sum = (u16)(sum + rd16(battle_factor_or_divisor));
    wr8(area_shape_or_attack + member, LO(sum));
}

/* Marks for each enemy which of the two things he can be robbed of he has on him. */
static void mark_loot(void)
{
    u8 enemy;

    wr16(countdown_or_order_fighter, 0);
    wr16(wait_order_spare, 0);
    wr16(countdown_or_order_place, 0);
    wr16(battle_work_first, 0);
    do {
        u16 at = rd16(battle_work_first);
        u8 kind;
        wr8(loot_marks_or_member_checked + 3 + at, 0);
        kind = rd8(who_stands + 3 + at);
        if (kind != NOBODY) {
            u16 loot;
            (void)multiply(kind, LOOT_RECORD, false);
            wr16(battle_work_fighter, rd16(battle_product_or_quotient));
            loot = rd16(battle_work_fighter);
            if (rd8(enemy_loot_records + 5 + loot) != 0) {
                at = rd16(battle_work_first);
                wr8(loot_marks_or_member_checked + 3 + at, 0x80);
            }
            loot = rd16(battle_work_fighter);
            if (rd8(enemy_loot_records + 4 + loot) != 0) {
                at = rd16(battle_work_first);
                wr8(loot_marks_or_member_checked + 3 + at, rd8(loot_marks_or_member_checked + 3 + at) | 0x40);
            }
        }
        inc8(battle_work_first);
        enemy = rd8(battle_work_first);
    } while (enemy < ENEMIES);
}

/*
 * @routine C1:FA8B BattleSetUp
 * WHAT IT DOES: Prepares a battle: the enemies' and the party's records, who stands where, the lists of
 * commands and items, the clocks, and everything the battle counts.
 * HOW: Calls the parts one after the other. The party's equipment is copied into the records from its
 * tables, and defence is the sum of stamina, armour and helmet, at most 255. For the strength of a
 * weapon's blow, accuracy (for the two who shoot) or strength should be added to the weapon's power; the
 * place of the weapon's record is worked out, but then the member's own address is used to look it up, so the
 * byte added is one from another table. The sum is cut to 8 bits without a limit, because the test asks for a
 * carry out of 16.
 * WAITS: no.
 * Entry: the formation and the party's saved records. Exit: nothing.
 */
void BattleSetUp(void)
{
    u16 i;
    u8 count;

    BattleMakeShowParty();
    BattleListFighters();
    fill(enemy_kind, 0x0400, 0);
    wr16(battle_work_fighter, 0);
    wr16(battle_work_record, 0);
    do {
        (void)BattleMakeEnemyRecord(rd16(battle_work_fighter));
        inc8(battle_work_fighter);
        count = rd8(enemies_counted);
    } while (count != rd8(battle_work_fighter));
    BattleNoteEnemyKinds();

    BattleCopyMemberRecord(0);
    bare_hands(fighter_record, fighter_level, fighter_weapon);
    BattleCopyMemberRecord(1);
    bare_hands(second_member_record, second_member_level, second_member_weapon);
    BattleCopyMemberRecord(2);
    bare_hands(third_member_record, third_member_level, third_member_weapon);
    list_party();
    count = rd8(party_counted);
    wr8(fighters_counted, (u8)(count + rd8(enemies_counted)));

    BattleMemberElements(0, 0x0000);
    BattleMemberElements(1, 0x0080);
    BattleMemberElements(2, 0x0100);
    BattleNoteAccessories();
    BattleClearCommandLists();
    wr16(battle_work_item, 0);
    list_commands();
    inc8(battle_work_item);
    list_commands();
    inc8(battle_work_item);
    list_commands();
    BattleListItems();
    (void)BattleListWeapons();
    clear_lists();

    wr16(battle_work_fighter, 0);
    BattleSetUpMemberFigures();
    inc8(battle_work_fighter);
    BattleSetUpMemberFigures();
    inc8(battle_work_fighter);
    BattleSetUpMemberFigures();
    wr16(battle_work_item, 0);
    wr16(battle_work_second, 0);
    wr16(battle_work_third, 0);
    copy_equipment(0x29, 0x43, 6);
    copy_equipment(0x27, 0x70, 3);
    copy_equipment(0x28, 0x48, 3);
    copy_equipment(0x2A, 0x4B, 4);

    wr16(battle_work_fifth, 0);
    wr8(strength_loop_spare, 0);
    i = 0;
    do {
        member_strength(i);
        i = (u16)(rd16(battle_work_fifth) + 2);
        wr16(battle_work_fifth, i);
    } while (i < 2 * PARTY);

    BattleClearClocks();
    BattleSetClockLengths();
    BattleStartWaits();
    BattleEquipmentEffects();
    BattleClearCounters();
    (void)BattleClearResults();
    BattleMarkNearDeath(0x0000);
    BattleMarkNearDeath(0x0080);
    BattleMarkNearDeath(0x0100);
    wr16(usual_most_hit_points, rd16(fighter_max_hp));
    wr16(usual_most_hit_points + 2, rd16(second_member_most_hit_points));
    wr16(usual_most_hit_points + 4, rd16(third_member_most_hit_points));
    BattleAccessoryAtStart(0);
    BattleAccessoryAtStart(1);
    BattleAccessoryAtStart(2);
    mark_loot();
    BattleNumberFighters();
    BattleAccessoryGivesState();
}

/*
 * @routine C1:FDAE BattleBareHandsWeapon
 * WHAT IT DOES: Finds the weapon number that stands for bare hands at a level.
 * HOW: One step for every 24 levels, from a fixed first number.
 * WAITS: no.
 * Entry: A the level; the carry goes through the division. Exit: A's low byte the weapon's number.
 */
u8 BattleBareHandsWeapon(u16 a, bool c)
{
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, 24);
    (void)BattleDivide(c);
    return (u8)(rd8(battle_product_or_quotient) + 0x44);
}
