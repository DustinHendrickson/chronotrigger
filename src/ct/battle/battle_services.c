/* Ways into routines of the battle's main part for its other part in a bank of its own: each calls one
   routine and returns far. */
#include "ct.h"

/*
 * @routine C1:FDBF BattleFarMultiply
 * WHAT IT DOES: Multiplies two numbers for code in another bank.
 * HOW: Calls the battle's multiplication.
 * WAITS: no.
 * Entry: the two numbers at $28 and $2A, the carry. Exit: the product at $2C; A only its high byte.
 */
u16 BattleFarMultiply(bool c)
{
    return BattleMultiply(c).a;
}

/*
 * @routine C1:FDC3 BattleFarStoreItem
 * WHAT IT DOES: Adds an item to the party's store for code in another bank.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: Y the item. Exit: nothing.
 */
void BattleFarStoreItem(u16 y)
{
    (void)BattleAddItem(y);
}

/*
 * @routine C1:FDC7 BattleFarMemberAttacks
 * WHAT IT DOES: Lets a party member strike with his weapon at once, for code in another bank.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: member and target in their places. Exit: nothing.
 */
void BattleFarMemberAttacks(void)
{
    (void)BattleMemberAttack();
}

/*
 * @routine C1:FDCB BattleFarRandom
 * WHAT IT DOES: Draws a random number for code in another bank.
 * HOW: Calls the battle's own routine for it.
 * WAITS: no.
 * Entry: A and X the two ends. Exit: A the number; Y only its high byte.
 */
struct r_a16_y16 BattleFarRandom(u16 a, u8 x)
{
    struct r_a16_x16_y16_c random = BattleRandomBetween(a, x);
    struct r_a16_y16 r;

    r.a = random.a;
    r.y = random.y;
    return r;
}

/*
 * @routine C1:FDCF BattleFarReturnItem
 * WHAT IT DOES: Gives back the item a member had picked and not used, for code in another bank.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: the member in his place. Exit: nothing.
 */
void BattleFarReturnItem(void)
{
    BattleGiveBackChosenItem();
}
