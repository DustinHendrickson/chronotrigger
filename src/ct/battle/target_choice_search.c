/* Whom an enemy's script action is meant for: by chance, by distance, and by how much HP is left. */
#include "ct.h"

enum { NONE = 0xFF, FIRST_ENEMY = 3, FIGHTERS = 11 };

/* The battle service that measures distances, and what it can look for. */
enum { SERVICE_DISTANCE = 5, NEAREST_MEMBER = 0, FARTHEST_MEMBER = 1, NEAREST_ENEMY = 2, FARTHEST_ENEMY = 3 };

/* Asks for the nearest or farthest fighter as seen from the acting enemy. */
static void ask_distance(u16 a, u8 what)
{
    wr8(distance_asker, (u8)(rd8(script_enemy) + FIRST_ENEMY));
    wr8(distance_question, what);
    BattleGfxServiceEntry(W(HI(a), SERVICE_DISTANCE));
}

/* The nearest or farthest other enemy; the actor itself as the answer means there is none. */
static void other_enemy_by_distance(u16 a, u8 what)
{
    u8 found;

    ask_distance(a, what);
    found = rd8(found_fighter);
    if (found == rd8(distance_asker)) {
        wr8(chosen_targets, NONE);
        wr8(chosen_count, 0);
        return;
    }
    wr8(chosen_targets, found);
    wr8(chosen_count, 1);
}

/* The enemy with the least HP, but not none. */
static void weakest_enemy(bool actor_too)
{
    u16 record, hp;
    u8 who;

    wr16(battle_work_fighter, 0xFFFF);
    wr8(battle_work_table, FIRST_ENEMY);
    do {
        who = rd8(battle_work_table);
        if (rd8(who_stands + who) != NONE && (actor_too || who != rd8(turn_actor))) {
            who = rd8(battle_work_table);
            record = rd16(fighter_record_places + (u8)(who << 1));
            hp = rd16(battle_work_fighter + 1 + record);
            if (hp != 0 && hp < rd16(battle_work_fighter)) {
                wr16(battle_work_fighter, hp);
                wr8(chosen_targets, rd8(battle_work_table));
            }
        }
        inc8(battle_work_table);
    } while (rd8(battle_work_table) < FIGHTERS);
    wr8(chosen_count, 1);
    wr8(battle_work_fighter + 1, 0);
}

/*
 * @routine C1:A452 BattleTargetMemberByChance
 * WHAT IT DOES: Target choice 5: a party member drawn by chance.
 * HOW: Settles who still stands first, then draws a number below 99 and cuts it at 33 and 66, again and again
 * until a member who stands comes out. With the whole party down the list stays empty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetMemberByChance(void)
{
    struct r_a16_x16_y16_c drawn;
    u16 who;

    wr8(chosen_count, 0);
    if (rd8(party_all_down) != 0) {
        return;
    }
    do {
        BattleUpdateFighterStands(0x0000, 0);
        BattleUpdateFighterStands(0x0080, 1);
        BattleUpdateFighterStands(0x0100, 2);
        if ((rd8(who_stands) & 0x80) && (rd8(who_stands + 1) & 0x80) && (rd8(who_stands + 2) & 0x80)) {
            return;
        }
        drawn = BattleRandomBetween(99, 0);
        if (LO(drawn.a) < 33) {
            who = 0;
        } else if (LO(drawn.a) < 66) {
            who = 1;
        } else {
            who = 2;
        }
    } while (rd8(who_stands + W(HI(drawn.a), who)) & 0x80);
    wr8(chosen_targets, (u8)who);
    wr8(chosen_count, 1);
}

/*
 * @routine C1:A4AF BattleTargetNearestMember
 * WHAT IT DOES: Target choice 6: the party member nearest to the enemy.
 * HOW: The battle display's distance service finds the member; the list stays empty if there is none or the
 * one found no longer stands.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetNearestMember(void)
{
    u8 found;

    wr8(chosen_count, 0);
    ask_distance(0, NEAREST_MEMBER);
    found = rd8(found_fighter);
    if (found & 0x80) {
        return;
    }
    if (rd8(who_stands + found) & 0x80) {
        return;
    }
    wr8(chosen_targets, rd8(found_fighter));
    wr8(chosen_count, 1);
    wr8(targets_left, 1);
}

/*
 * @routine C1:A4E0 BattleTargetFarthestMember
 * WHAT IT DOES: Target choice 7: the party member farthest from the enemy.
 * HOW: The battle display's distance service finds the member; the list stays empty if there is none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetFarthestMember(void)
{
    u8 found;

    wr8(chosen_count, 0);
    ask_distance(0, FARTHEST_MEMBER);
    found = rd8(found_fighter);
    if (found & 0x80) {
        return;
    }
    wr8(chosen_targets, found);
    wr8(chosen_count, 1);
    wr8(targets_left, 1);
}

/*
 * @routine C1:A508 BattleTargetWeakestMember
 * WHAT IT DOES: Target choice 8: the party member with the least HP, but not none.
 * HOW: The first member's HP should be the number to beat, and 32767 if it is 0. The test for that looks at a
 * register that is always 0, so 32767 always stands there: the second or third member is taken whenever one
 * of them has HP, and the first only when both are down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetWeakestMember(void)
{
    u16 hp;

    wr16(battle_work_fighter, 0x7FFF);
    wr8(chosen_targets, 0);
    hp = rd16(second_member_hp);
    if (hp != 0 && hp < rd16(battle_work_fighter)) {
        wr16(battle_work_fighter, hp);
        wr8(chosen_targets, 1);
    }
    hp = rd16(third_member_hp);
    if (hp != 0 && hp < rd16(battle_work_fighter)) {
        wr16(battle_work_fighter, hp);
        wr8(chosen_targets, 2);
    }
    wr8(chosen_count, 1);
    wr8(battle_work_fighter + 1, 0);
}

/*
 * @routine C1:A709 BattleTargetNearestOtherEnemy
 * WHAT IT DOES: Target choice 17: the other enemy nearest to the actor.
 * HOW: The battle display's distance service; the actor itself as the answer means there is none.
 * WAITS: no.
 * Entry: A's high byte goes on to the service. Exit: nothing.
 */
void BattleTargetNearestOtherEnemy(u16 a)
{
    other_enemy_by_distance(a, NEAREST_ENEMY);
}

/*
 * @routine C1:A737 BattleTargetFarthestOtherEnemy
 * WHAT IT DOES: Target choice 18: the other enemy farthest from the actor.
 * HOW: The battle display's distance service; the actor itself as the answer means there is none.
 * WAITS: no.
 * Entry: A's high byte goes on to the service. Exit: nothing.
 */
void BattleTargetFarthestOtherEnemy(u16 a)
{
    other_enemy_by_distance(a, FARTHEST_ENEMY);
}

/*
 * @routine C1:A765 BattleTargetWeakestEnemy
 * WHAT IT DOES: Target choice 19: the enemy with the least HP, but not none; the actor may be it.
 * HOW: Goes through the enemies who are in the battle and keeps the least HP seen. The list has one entry
 * even if nobody was found.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetWeakestEnemy(void)
{
    weakest_enemy(true);
}

/*
 * @routine C1:AA61 BattleTargetWeakestOtherEnemy
 * WHAT IT DOES: Target choice 26: the other enemy with the least HP, but not none.
 * HOW: As choice 19, with the actor left out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetWeakestOtherEnemy(void)
{
    weakest_enemy(false);
}

/*
 * @routine C1:AB9B BattleTargetStrongestMember
 * WHAT IT DOES: Target choice 37: the party member with the most HP.
 * HOW: Each member with as much as the best so far or more takes over.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetStrongestMember(void)
{
    u16 hp = rd16(fighter_hp);

    wr16(battle_work_fighter, hp);
    wr8(chosen_targets, 0);
    hp = rd16(second_member_hp);
    if (hp >= rd16(battle_work_fighter)) {
        wr16(battle_work_fighter, hp);
        wr8(chosen_targets, 1);
    }
    hp = rd16(third_member_hp);
    if (hp >= rd16(battle_work_fighter)) {
        wr16(battle_work_fighter, hp);
        wr8(chosen_targets, 2);
    }
    wr8(chosen_count, 1);
    wr8(battle_work_fighter + 1, 0);
}

/*
 * @routine C1:ABC9 BattleTargetOtherEnemyByChance
 * WHAT IT DOES: Target choice 38: one of the other enemies, drawn by chance.
 * HOW: Lists the others who are in the battle and draws a place in the list. The loop that should empty the
 * rest of the list compares with 0 and stops after the second entry.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetOtherEnemyByChance(void)
{
    struct r_a16_x16_y16_c drawn;
    u16 who, count = 0;

    wr8(saved_strength, 0);
    wr8(battle_work_third, (u8)(rd8(script_enemy) + FIRST_ENEMY));
    for (who = FIRST_ENEMY; who != FIGHTERS; who++) {
        if (who != rd16(battle_work_third) && rd8(who_stands + who) != NONE) {
            wr8(chosen_targets + count, (u8)who);
            count++;
        }
    }
    if (count >= 2) {
        drawn = BattleRandomBetween(count, 0);
        wr8(chosen_targets, rd8(chosen_targets + drawn.a));
        wr8(chosen_targets + 1, NONE);
        count = 1;
    }
    wr8(chosen_count, (u8)count);
}
