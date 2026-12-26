/* Ending the states of fighters: by an item or technique, and for the whole party when the battle is over. */
#include "ct.h"

/*
 * @routine C1:DB5E BattleClearStates
 * WHAT IT DOES: Ends the harmful states of a target, and brings him up again if the item or technique
 * does that.
 * HOW: Bit 7 of the first number lifts the fall. All of the second row of states goes; of the first and
 * the third the bits that are not harm stay. For a party member the countdowns of the ended states stop
 * too, and one more mark of his is cleared while it is below 3.
 * WAITS: no.
 * Entry: the first number as said, the target chosen. Exit: nothing.
 */
void BattleClearStates(void)
{
    u16 target = rd16(target_record);
    u8 who;

    if (rd8(attack_number_1) & 0x80) {
        wr8(fighter_down_state + target, rd8(fighter_down_state + target) & 0x7F);
    }
    wr8(fighter_down_state + target, rd8(fighter_down_state + target) & 0xC0);
    clear8(fighter_ailments + target, 0xFF);
    wr8(fighter_third_states + target, rd8(fighter_third_states + target) & 0xC2);
    who = rd8(struck_fighter);
    if (who < 3) {
        wr8(state_timer_marks + who, 0);
        wr8(fourth_row_02_clock_marks + who, 0);
        wr8(poison_clock_marks + who, 0);
        wr8(slow_clock_marks + who, 0);
        wr8(second_row_10_clock_marks + who, 0);
        if (rd8(member_state_spare + who) < 3) {
            wr8(member_state_spare + who, 0);
        }
    }
}

/*
 * @routine C1:EA9D BattleEndPartyStates
 * WHAT IT DOES: Ends all states of the three party members at the end of a battle, all but having fallen.
 * HOW: Nine rows of the record are emptied, of the first only the bit for the fallen stays. The mark for few
 * hit points goes too, and one more mark of each member.
 * WAITS: no.
 * Entry: the carry goes through the first product. Exit: A only its high byte; the carry set.
 */
struct r_a16_c BattleEndPartyStates(bool c)
{
    struct r_a16_c r = { 3, true };
    u8 who;

    wr16(attack_number_1, 0);
    do {
        u16 member;
        wr8(turn_actor, rd8(attack_number_1));
        (void)BattleFindAttacker(c);
        member = rd16(attacker_record);
        wr8(fighter_ailments + member, 0);
        wr8(fighter_third_states + member, 0);
        wr8(fighter_help_states + member, 0);
        wr8(fighter_barrier_states + member, 0);
        wr8(fighter_guards_fallen + member, 0);
        wr8(fighter_immunities + member, 0);
        wr8(fighter_guards_third + member, 0);
        wr8(fighter_gear_help + member, 0);
        wr8(fighter_gear_barriers + member, 0);
        wr8(fighter_down_state + member, rd8(fighter_down_state + member) & 0x80);
        wr8(fighter_marks + member, rd8(fighter_marks + member) & 0xFE);
        who = rd8(attack_number_1);
        wr8(member_state_spare + who, 0);
        inc8(attack_number_1);
        who = rd8(attack_number_1);
        c = false;
    } while (who < 3);
    return r;
}

/*
 * @routine C1:EAE8 BattleLiftTheFallen
 * WHAT IT DOES: Takes the last mark, that of having fallen, from the three party members after a battle.
 * HOW: The mark is tested before it is cleared, but both ways lead to the same place.
 * WAITS: no.
 * Entry: the carry goes through the first product. Exit: nothing.
 */
void BattleLiftTheFallen(bool c)
{
    u8 who;

    wr16(attack_number_1, 0);
    do {
        u16 member;
        wr8(turn_actor, rd8(attack_number_1));
        BattleWeaponChangeSkipped();
        (void)BattleFindAttacker(c);
        member = rd16(attacker_record);
        (void)rd8(fighter_down_state + member);
        wr8(fighter_down_state + member, 0);
        inc8(attack_number_1);
        who = rd8(attack_number_1);
        c = false;
    } while (who < 3);
}
