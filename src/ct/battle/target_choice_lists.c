/* Whom an enemy's script action is meant for: the plain lists and the single, fixed fighters. */
#include "ct.h"

enum { NONE = 0xFF, MEMBERS = 3, FIRST_ENEMY = 3, FIGHTERS = 11 };

/*
 * Adds the fighters from `who` up to `end` that stand in the battle to the list, from its place `count` on.
 */
static u16 add_present(u16 count, u16 who, u16 end)
{
    for (; who != end; who++) {
        if (rd8(who_stands + who) != NONE) {
            wr8(chosen_targets + count, (u8)who);
            count++;
        }
    }
    return count;
}

/* The list is one fighter. */
static void aim_at(u8 who)
{
    wr8(chosen_targets, who);
    wr8(chosen_count, 1);
}

/*
 * @routine C1:A3F6 BattleTargetNobody
 * WHAT IT DOES: Target choice 0: leaves the list as it is, which is empty.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetNobody(void)
{
}

/*
 * @routine C1:A3F7 BattleTargetWholeParty
 * WHAT IT DOES: Target choice 1: every party member who stands.
 * HOW: Goes through the list of fighters who are in the battle.
 * WAITS: no.
 * Entry: nothing. Exit: how many there are.
 */
u16 BattleTargetWholeParty(void)
{
    u16 count = add_present(0, 0, MEMBERS);

    wr8(chosen_count, (u8)count);
    return count;
}

/*
 * @routine C1:A411 BattleTargetEverybody
 * WHAT IT DOES: Target choice 2: every party member and every enemy who stands.
 * HOW: The party's list, and the enemies after it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEverybody(void)
{
    wr8(chosen_count, (u8)add_present(BattleTargetWholeParty(), FIRST_ENEMY, FIGHTERS));
}

/*
 * @routine C1:A42E BattleTargetSelf
 * WHAT IT DOES: Target choice 3: the enemy itself.
 * HOW: Its number among the enemies and 3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetSelf(void)
{
    aim_at((u8)(rd8(script_enemy) + FIRST_ENEMY));
}

/*
 * @routine C1:A43D BattleTargetLastAttacker
 * WHAT IT DOES: Target choice 4: the one who struck this enemy last.
 * HOW: The low 4 bits of the first of the four bytes that keep what was last done to the enemy.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetLastAttacker(void)
{
    u8 record = (u8)(rd8(script_enemy) << 2);

    aim_at(rd8(last_attack_notes + 12 + record) & 0x0F);
}

/*
 * @routine C1:A6C3 BattleTargetOtherEnemies
 * WHAT IT DOES: Target choice 15: all enemies but the one who acts.
 * HOW: Goes through the enemies who are in the battle and leaves the actor out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetOtherEnemies(void)
{
    u16 who, count = 0;

    wr8(saved_strength, 0);
    wr8(battle_work_third, (u8)(rd8(script_enemy) + FIRST_ENEMY));
    for (who = FIRST_ENEMY; who != FIGHTERS; who++) {
        if (who != rd16(battle_work_third)) {
            count = add_present(count, who, (u16)(who + 1));
        }
    }
    wr8(chosen_count, (u8)count);
}

/*
 * @routine C1:A6ED BattleTargetAllEnemies
 * WHAT IT DOES: Target choice 16: all enemies, the actor too.
 * HOW: Goes through the enemies who are in the battle.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetAllEnemies(void)
{
    wr8(chosen_count, (u8)add_present(0, FIRST_ENEMY, FIGHTERS));
}

/*
 * @routine C1:AAAB BattleTargetEnemyPlace1
 * WHAT IT DOES: Target choice 27: the enemy in the first place.
 * HOW: Fighter 3, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace1(void)
{
    aim_at(3);
}

/*
 * @routine C1:AAB6 BattleTargetEnemyPlace2
 * WHAT IT DOES: Target choice 28: the enemy in the second place.
 * HOW: Fighter 4, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace2(void)
{
    aim_at(4);
}

/*
 * @routine C1:AAC1 BattleTargetEnemyPlace3
 * WHAT IT DOES: Target choice 29: the enemy in the third place.
 * HOW: Fighter 5, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace3(void)
{
    aim_at(5);
}

/*
 * @routine C1:AACC BattleTargetEnemyPlace4
 * WHAT IT DOES: Target choice 2A: the enemy in the fourth place.
 * HOW: Fighter 6, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace4(void)
{
    aim_at(6);
}

/*
 * @routine C1:AAD7 BattleTargetEnemyPlace5
 * WHAT IT DOES: Target choice 2B: the enemy in the fifth place.
 * HOW: Fighter 7, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace5(void)
{
    aim_at(7);
}

/*
 * @routine C1:AAE2 BattleTargetEnemyPlace6
 * WHAT IT DOES: Target choice 2C: the enemy in the sixth place.
 * HOW: Fighter 8, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace6(void)
{
    aim_at(8);
}

/*
 * @routine C1:AAED BattleTargetEnemyPlace7
 * WHAT IT DOES: Target choice 2D: the enemy in the seventh place.
 * HOW: Fighter 9, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace7(void)
{
    aim_at(9);
}

/*
 * @routine C1:AAF8 BattleTargetEnemyPlace8
 * WHAT IT DOES: Target choice 2E: the enemy in the eighth place.
 * HOW: Fighter 10, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace8(void)
{
    aim_at(10);
}

/*
 * @routine C1:AB4E BattleTargetMemberPlace1
 * WHAT IT DOES: Target choice 30: the first party member.
 * HOW: Fighter 0, whether the member stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetMemberPlace1(void)
{
    aim_at(0);
}

/*
 * @routine C1:AB59 BattleTargetMemberPlace2
 * WHAT IT DOES: Target choice 31: the second party member.
 * HOW: Fighter 1, whether the member stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetMemberPlace2(void)
{
    aim_at(1);
}

/*
 * @routine C1:AB64 BattleTargetMemberPlace3
 * WHAT IT DOES: Target choice 32: the third party member.
 * HOW: Fighter 2, whether the member stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetMemberPlace3(void)
{
    aim_at(2);
}

/*
 * @routine C1:AB6F BattleTargetEnemyPlace1Again
 * WHAT IT DOES: Target choice 33: the enemy in the first place, as choice 27.
 * HOW: Fighter 3, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace1Again(void)
{
    aim_at(3);
}

/*
 * @routine C1:AB7A BattleTargetEnemyPlace2Again
 * WHAT IT DOES: Target choice 34: the enemy in the second place, as choice 28.
 * HOW: Fighter 4, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace2Again(void)
{
    aim_at(4);
}

/*
 * @routine C1:AB85 BattleTargetEnemyPlace3Again
 * WHAT IT DOES: Target choice 35: the enemy in the third place, as choice 29.
 * HOW: Fighter 5, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace3Again(void)
{
    aim_at(5);
}

/*
 * @routine C1:AB90 BattleTargetEnemyPlace4Again
 * WHAT IT DOES: Target choice 36: the enemy in the fourth place, as choice 2A.
 * HOW: Fighter 6, whether it stands or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetEnemyPlace4Again(void)
{
    aim_at(6);
}
