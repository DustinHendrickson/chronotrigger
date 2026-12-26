/* Whom an enemy's script action is meant for, by the states the fighters are in. */
#include "ct.h"

enum { NONE = 0xFF, FIRST_ENEMY = 3, FIGHTERS = 11, ENEMIES = 8 };

/* What stands beside the fighter's number in the list of targets while it is made. */
enum { FAVOURED = 0x80, SENDS_TO_FARTHEST = 0x40, WHO = 0x0F };

/* The list starts empty. */
static void start_list(void)
{
    wr8(chosen_count, 0);
    wr8(decoys_found, 0);
    wr8(favoured_found, 0);
}

/* Puts one member on the list out of those whose record has a bit of `bits` in its byte `place`. */
static void member_in_state(u8 place, u8 bits)
{
    start_list();
    wr8(battle_work_third, place);
    wr8(states_asked, bits);
    wr8(member_asked, 0);
    BattleTargetAddIfInState(0);
    inc8(member_asked);
    BattleTargetAddIfInState(2);
    inc8(member_asked);
    BattleTargetAddIfInState(4);
    BattleTargetTakeOne();
}

/* What the search among the enemies starts with. */
static void start_enemy_search(u8 place, u8 bits)
{
    start_list();
    wr16(battle_work_table, FIRST_ENEMY * 2);
    wr8(battle_work_third, place);
    wr8(states_asked, bits);
    wr8(member_asked, FIRST_ENEMY);
}

/* The next enemy; false after the last. */
static bool next_enemy(void)
{
    inc8(member_asked);
    return rd8(member_asked) < FIGHTERS;
}

/* The same as member_in_state among the enemies, with the actor or without. */
static void enemy_in_state(u8 place, u8 bits, bool actor_too)
{
    u16 record = FIRST_ENEMY * 2;
    bool skip;

    start_enemy_search(place, bits);
    do {
        skip = false;
        if (!actor_too) {
            u8 who = rd8(member_asked);

            skip = who == rd8(turn_actor);
        }
        if (!skip) {
            BattleTargetAddIfInState(record);
        }
        record = (u16)(rd16(battle_work_table) + 2);
        wr16(battle_work_table, record);
    } while (next_enemy());
    BattleTargetTakeOne();
}

/*
 * @routine C1:A541 BattleTargetMemberAnyStateByte1
 * WHAT IT DOES: Target choice 09: one of the members with any bit of the first state byte.
 * HOW: Byte 1D of the record, any bit; the search is the common one for the party.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberAnyStateByte1(void)
{
    wr16(battle_work_third, 0x1D);
    BattleTargetMemberByAnyState();
}

/*
 * @routine C1:A54B BattleTargetMemberAnyStateByte2
 * WHAT IT DOES: Target choice 0A: one of the members with any bit of the second state byte.
 * HOW: Byte 1E of the record, any bit; the search is the common one for the party.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberAnyStateByte2(void)
{
    wr16(battle_work_third, 0x1E);
    BattleTargetMemberByAnyState();
}

/*
 * @routine C1:A555 BattleTargetMemberAnyStateByte3
 * WHAT IT DOES: Target choice 0B: one of the members with any bit of the third state byte.
 * HOW: Byte 1F of the record, any bit; the search is the common one for the party.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberAnyStateByte3(void)
{
    wr16(battle_work_third, 0x1F);
    BattleTargetMemberByAnyState();
}

/*
 * @routine C1:A55F BattleTargetMemberAnyStateByte4
 * WHAT IT DOES: Target choice 0C: one of the members with any bit of the fourth state byte.
 * HOW: Byte 20 of the record, any bit; the search is the common one for the party.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberAnyStateByte4(void)
{
    wr16(battle_work_third, 0x20);
    BattleTargetMemberByAnyState();
}

/*
 * @routine C1:A569 BattleTargetMemberAnyStateByte5
 * WHAT IT DOES: Target choice 0D: one of the members with any bit of the fifth state byte.
 * HOW: Byte 21 of the record, any bit; the search is the common one for the party.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberAnyStateByte5(void)
{
    wr16(battle_work_third, 0x21);
    BattleTargetMemberByAnyState();
}

/*
 * @routine C1:A573 BattleTargetMemberAsleep
 * WHAT IT DOES: Target choice 0E: one of the members who sleep.
 * HOW: Byte 1E of the record, bits 02, looked at for each member; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberAsleep(void)
{
    member_in_state(0x1E, 0x02);
}

/*
 * @routine C1:A5A3 BattleTargetMemberStopped
 * WHAT IT DOES: Target choice 0F: one of the members who are stopped.
 * HOW: Byte 1E of the record, bits 80, looked at for each member; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberStopped(void)
{
    member_in_state(0x1E, 0x80);
}

/*
 * @routine C1:A5D3 BattleTargetMemberConfused
 * WHAT IT DOES: Target choice 10: one of the members who are confused.
 * HOW: Byte 1E of the record, bits 04, looked at for each member; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberConfused(void)
{
    member_in_state(0x1E, 0x04);
}

/*
 * @routine C1:A603 BattleTargetMemberStateByte5Bit2
 * WHAT IT DOES: Target choice 11: one of the members with bit 2 of the fifth state byte.
 * HOW: Byte 21 of the record, bits 04, looked at for each member; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberStateByte5Bit2(void)
{
    member_in_state(0x21, 0x04);
}

/*
 * @routine C1:A633 BattleTargetMemberStateByte5Bit6
 * WHAT IT DOES: Target choice 12: one of the members with bit 6 of the fifth state byte.
 * HOW: Byte 21 of the record, bits 40, looked at for each member; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberStateByte5Bit6(void)
{
    member_in_state(0x21, 0x40);
}

/*
 * @routine C1:A663 BattleTargetMemberStateByte4Bit4
 * WHAT IT DOES: Target choice 13: one of the members with bit 4 of the fourth state byte.
 * HOW: Byte 20 of the record, bits 10, looked at for each member; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberStateByte4Bit4(void)
{
    member_in_state(0x20, 0x10);
}

/*
 * @routine C1:A693 BattleTargetMemberRecordByte1Bit3
 * WHAT IT DOES: Target choice 14: one of the members with bit 3 of the second byte of their record.
 * HOW: Byte 01 of the record, bits 08, looked at for each member; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetMemberRecordByte1Bit3(void)
{
    member_in_state(0x01, 0x08);
}

/*
 * @routine C1:A7A9 BattleTargetOthersAnyStateByte1
 * WHAT IT DOES: Target choice 1A: one of the other enemies with any bit of the first state byte.
 * HOW: Byte 1D of the record, bits FF, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetOthersAnyStateByte1(void)
{
    enemy_in_state(0x1D, 0xFF, false);
}

/*
 * @routine C1:A7E5 BattleTargetEnemiesAnyStateByte1
 * WHAT IT DOES: Target choice 1B: one of the enemies, the actor too, with any bit of the first state byte.
 * HOW: Byte 1D of the record, bits FF, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetEnemiesAnyStateByte1(void)
{
    enemy_in_state(0x1D, 0xFF, true);
}

/*
 * @routine C1:A819 BattleTargetOthersAnyStateByte2
 * WHAT IT DOES: Target choice 1C: one of the other enemies with any bit of the second state byte.
 * HOW: Byte 1E of the record, bits FF, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetOthersAnyStateByte2(void)
{
    enemy_in_state(0x1E, 0xFF, false);
}

/*
 * @routine C1:A855 BattleTargetEnemiesAnyStateByte2
 * WHAT IT DOES: Target choice 1D: one of the enemies, the actor too, with any bit of the second state byte.
 * HOW: Byte 1E of the record, bits FF, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetEnemiesAnyStateByte2(void)
{
    enemy_in_state(0x1E, 0xFF, true);
}

/*
 * @routine C1:A889 BattleTargetOthersAnyStateByte3
 * WHAT IT DOES: Target choice 1E: one of the other enemies with any bit of the third state byte.
 * HOW: Byte 1F of the record, bits FF, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetOthersAnyStateByte3(void)
{
    enemy_in_state(0x1F, 0xFF, false);
}

/*
 * @routine C1:A8C5 BattleTargetEnemiesAnyStateByte3
 * WHAT IT DOES: Target choice 1F: one of the enemies, the actor too, with any bit of the third state byte.
 * HOW: Byte 1F of the record, bits FF, looked at for each enemy; then the choice among those found.
 * The offset into the list of records should go up by 2 each time, but the routine stores what the look at
 * the enemy handed back in its place. So from the third enemy on it is looked up at a chance place of that
 * list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetEnemiesAnyStateByte3(void)
{
    u16 record = FIRST_ENEMY * 2;

    start_enemy_search(0x1F, 0xFF);
    do {
        u8 found = BattleTargetAddIfInState(record);

        record = (u16)(rd16(battle_work_table) + 2);
        wr8(battle_work_table, found);
    } while (next_enemy());
    BattleTargetTakeOne();
}

/*
 * @routine C1:A8F9 BattleTargetOthersAsleep
 * WHAT IT DOES: Target choice 20: one of the other enemies who sleep.
 * HOW: Byte 1E of the record, bits 02, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetOthersAsleep(void)
{
    enemy_in_state(0x1E, 0x02, false);
}

/*
 * @routine C1:A935 BattleTargetOthersStopped
 * WHAT IT DOES: Target choice 21: one of the other enemies who are stopped.
 * HOW: Byte 1E of the record, bits 80, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetOthersStopped(void)
{
    enemy_in_state(0x1E, 0x80, false);
}

/*
 * @routine C1:A971 BattleTargetOthersConfused
 * WHAT IT DOES: Target choice 22: one of the other enemies who are confused.
 * HOW: Byte 1E of the record, bits 04, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetOthersConfused(void)
{
    enemy_in_state(0x1E, 0x04, false);
}

/*
 * @routine C1:A9AD BattleTargetOthersStateByte5Bit6
 * WHAT IT DOES: Target choice 23: one of the other enemies with bit 6 of the fifth state byte.
 * HOW: Byte 21 of the record, bits 40, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetOthersStateByte5Bit6(void)
{
    enemy_in_state(0x21, 0x40, false);
}

/*
 * @routine C1:A9E9 BattleTargetOthersStateByte1Bit1
 * WHAT IT DOES: Target choice 24: one of the other enemies with bit 1 of the first state byte.
 * HOW: Byte 1D of the record, bits 02, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetOthersStateByte1Bit1(void)
{
    enemy_in_state(0x1D, 0x02, false);
}

/*
 * @routine C1:AA25 BattleTargetOthersRecordByte19Bit0
 * WHAT IT DOES: Target choice 25: one of the other enemies with bit 0 of byte 19 of their record.
 * HOW: Byte 19 of the record, bits 01, looked at for each enemy; then the choice among those found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; without a match the list is empty.
 */
void BattleTargetOthersRecordByte19Bit0(void)
{
    enemy_in_state(0x19, 0x01, false);
}

/*
 * @routine C1:AB03 BattleTargetEnemyReserved
 * WHAT IT DOES: Target choice 2F: one of the enemy places whose flags have bit 7 set, by chance.
 * HOW: The places are listed by their number among the enemies, from 0, not by the fighter's number, which is
 * 3 more. With one or none the list stays; of several one is drawn and the rest of the list is emptied.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyReserved(void)
{
    struct r_a16_x16_y16_c drawn;
    u16 i, count = 0;

    for (i = 0; i < ENEMIES; i++) {
        if (rd8(enemy_place_flags + i) & 0x80) {
            wr8(chosen_targets + count, (u8)i);
            count++;
        }
    }
    if (count == 0) {
        wr8(chosen_count, 0);
        return;
    }
    wr8(chosen_count, (u8)count);
    if (count < 2) {
        return;
    }
    drawn = BattleRandomBetween(rd8(chosen_count), 0);
    wr8(chosen_targets, rd8(chosen_targets + drawn.a));
    for (i = 1; i < FIGHTERS; i++) {
        wr8(chosen_targets + i, NONE);
    }
    wr8(chosen_count, 1);
}

/*
 * @routine C1:AD68 BattleTargetMemberByAnyState
 * WHAT IT DOES: Puts one party member on the list out of those who have any bit of a state byte.
 * HOW: Looks at each member with all bits asked for, then lets the choice routine take one.
 * WAITS: no.
 * Entry: the place of the state byte in the record stands in the scratch place. Exit: nothing.
 */
void BattleTargetMemberByAnyState(void)
{
    start_list();
    wr16(enemy_tested, 0);
    wr8(states_asked, 0xFF);
    wr8(member_asked, 0);
    wr8(chosen_count, 0);
    BattleTargetAddIfInState(0);
    wr8(member_asked, 1);
    BattleTargetAddIfInState(2);
    wr8(member_asked, 2);
    BattleTargetAddIfInState(4);
    BattleTargetTakeOne();
}

/*
 * @routine C1:ADA1 BattleTargetTakeOne
 * WHAT IT DOES: Takes one fighter out of the list of those found: the first in the battle's order of
 * preference.
 * HOW: The order is a shuffled list of numbers made at the battle's start. When a fighter with bit 4 of the
 * fourth state byte is among those found, only such a one may be taken: if the first match has no such mark,
 * the original goes round for ever, and so does this. When the one taken has bit 5 of that byte, the member
 * farthest away is taken instead.
 * WAITS: no.
 * Entry: the list, its length and how many have each mark. Exit: the list with one fighter, or empty.
 */
void BattleTargetTakeOne(void)
{
    u8 count = rd8(chosen_count);
    u16 at = 0, order = 0;
    u8 entry, favoured;

    if (count == 0) {
        BattleTargetTaken();
        return;
    }
    if (count < 2) {
        BattleTargetKeepFirst();
        return;
    }
    favoured = rd8(favoured_found);
    for (;;) {
        entry = rd8(chosen_targets + at) & WHO;
        if (entry == rd8(enemy_search_order + order)) {
            entry = rd8(chosen_targets + at);
            if (favoured == 0 || (entry & FAVOURED)) {
                break;
            }
            continue;
        }
        at++;
        if ((u8)at >= rd8(chosen_count)) {
            at = 0;
            order++;
            if (order >= ENEMIES) {
                BattleTargetKeepFirst();
                return;
            }
        }
    }
    wr8(chosen_targets, entry);
    if (rd8(decoys_found) == 0) {
        BattleTargetKeepFirst();
        return;
    }
    if (!(rd8(chosen_targets) & SENDS_TO_FARTHEST)) {
        BattleTargetKeepFirst();
        return;
    }
    BattleTargetFarthestMember();
    BattleTargetTaken();
}

/*
 * @routine C1:AE0D BattleTargetTakeNone
 * WHAT IT DOES: Empties the list of targets. Nothing is known to reach it.
 * HOW: Sets its length to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetTakeNone(void)
{
    wr8(chosen_count, 0);
    BattleTargetTaken();
}

/*
 * @routine C1:AE13 BattleTargetKeepFirst
 * WHAT IT DOES: Makes the first fighter of the list the only one.
 * HOW: Length 1, and the marks beside the fighter's number go.
 * WAITS: no.
 * Entry: the list. Exit: nothing.
 */
void BattleTargetKeepFirst(void)
{
    wr8(chosen_count, 1);
    wr8(chosen_targets, rd8(chosen_targets) & WHO);
    BattleTargetTaken();
}

/*
 * @routine C1:AE20 BattleTargetTaken
 * WHAT IT DOES: Nothing: the common end of the choice.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetTaken(void)
{
}

/*
 * @routine C1:AE70 BattleTargetAddIfInState
 * WHAT IT DOES: Puts a fighter on the list if its record has one of the bits asked for and the fighter is not
 * down.
 * HOW: Bits 5 and 4 of the fourth state byte are noted beside the number, as bits 6 and 7, and counted.
 * WAITS: no.
 * Entry: x twice the fighter's number; the number, the place in the record and the bits in their places.
 * Exit: the last byte looked at, which one caller stores by mistake.
 */
u8 BattleTargetAddIfInState(u16 x)
{
    u8 who, v, at;
    u16 record, place;

    wr8(saved_strength, 0);
    who = rd8(member_asked);
    v = rd8(who_stands + who);
    if (v != NONE) {
        record = rd16(fighter_record_places + x);
        wr16(battle_work_fourth, record);
        place = (u16)(record + rd16(battle_work_third));
        v = rd8(battle_work_first + place);
        if (v & rd8(states_asked)) {
            record = rd16(battle_work_fourth);
            v = rd8(saved_states + record);
            if (!(v & 0x80)) {
                at = rd8(chosen_count);
                wr8(chosen_targets + at, rd8(member_asked));
                inc8(chosen_count);
                record = rd16(battle_work_fourth);
                if (rd8(added_effect_kept + record) & 0x20) {
                    wr8(chosen_targets + at, rd8(chosen_targets + at) | SENDS_TO_FARTHEST);
                    inc8(decoys_found);
                }
                v = rd8(added_effect_kept + record);
                if (v & 0x10) {
                    v = rd8(chosen_targets + at) | FAVOURED;
                    wr8(chosen_targets + at, v);
                    inc8(favoured_found);
                }
            }
        }
    }
    wr8(saved_speed, 0);
    return v;
}
