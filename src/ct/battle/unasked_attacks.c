/* Blows nobody ordered: those of berserk and confused members, and answers to an enemy's attack. */
#include "ct.h"

enum { NOBODY = 0xFF };

/* Has a member strike a target with his weapon now. */
static void strike(u8 member, u8 target)
{
    wr8(turn_targets, target);
    wr8(member_order_kind, 0x80);
    wr8(turn_actor, member);
    BattleFarMemberAttacks();
}

/*
 * @routine FD:AB30 BattleActOnItsOwn
 * WHAT IT DOES: Lets a member who is berserk or confused act by himself when his turn comes.
 * HOW: Berserk he strikes an enemy picked at random; confused anybody but himself, friend or enemy. Places
 * where nobody stands are drawn again. For a berserk enemy only the note is made.
 * WAITS: no.
 * Entry: X the fighter's record, Y his number; A only its high byte. Exit: a note that the turn is used, or
 * 0.
 */
void BattleActOnItsOwn(u16 a, u16 x, u16 y)
{
    struct r_a16_y16 random;
    u8 high = HI(a);
    u8 states;

    wr8(turn_cleared_byte, 0);
    wr8(action_failed, 0);
    states = rd8(fighter_barrier_states + x);
    states |= rd8(fighter_gear_barriers + x);
    if (states & 0x80) {
        if (y < 3) {
            do {
                random = BattleFarRandom(W(high, 11), 3);
                high = HI(random.a);
            } while (rd8(who_stands + random.a) == NOBODY);
            strike(LO(y), LO(random.a));
        }
        inc8(action_failed);
    } else if (rd8(fighter_ailments + x) & 0x04) {
        wr16(battle_work_sixth, y);
        do {
            random = BattleFarRandom(11, 0);
        } while (random.a == rd16(battle_work_sixth) || rd8(who_stands + random.a) == NOBODY);
        strike(LO(y), LO(random.a));
        inc8(action_failed);
    }
}

/* Whether a member who was hit answers: he must stand, have his senses, wear what makes him answer, and the
   random number must be under its chance. The number of his place goes on in Y. */
static bool will_answer(u16 *member)
{
    struct r_a16_y16 random;
    u16 record = W(LO(*member), HI(*member)) >> 1;

    wr16(battle_work_fourth, record);
    if ((rd8(fighter_down_state + record) & 0x80) || (rd8(fighter_ailments + record) & 0x8F)
        || !(rd8(fighter_accessory_uses + record) & 0x40)) {
        return false;
    }
    random = BattleFarRandom(100, 0);
    *member = W(HI(random.y), LO(*member));
    record = rd16(battle_work_fourth);
    return LO(random.a) < rd8(fighter_accessory_value + record);
}

/*
 * @routine FD:AC6E BattleAnswerAttack
 * WHAT IT DOES: Lets the members who were just attacked strike back, if what they wear makes them.
 * HOW: Goes through the three who were hit. By chance one either strikes the attacker at once or has his wait
 * cut to 1, as what he wears says. It stops when the attacker has fallen.
 * WAITS: no.
 * Entry: the mark that an attack was made on the party, the list of those hit, the attacker at $22. Exit: the
 * mark is cleared.
 */
void BattleAnswerAttack(void)
{
    u8 place;

    if (rd8(party_may_answer) != 0) {
        wr8(struck_place, 0);
        do {
            u16 member;
            place = rd8(struck_place);
            member = rd8(fighters_struck + place);
            if (member != NOBODY && will_answer(&member)) {
                u16 record = rd16(battle_work_fourth);
                if (!(rd8(fighter_accessory_row + record) & 0x80)) {
                    wr8(turn_waits + member, 1);
                } else {
                    u16 target;
                    wr8(turn_actor, LO(member));
                    wr8(turn_targets, rd8(attacker_to_answer));
                    BattleFarMemberAttacks();
                    target = rd8(turn_targets);
                    target = W(LO(target), 0) >> 1;
                    if (rd8(fighter_down_state + target) & 0x80) {
                        break;
                    }
                }
            }
            inc8(struck_place);
            place = rd8(struck_place);
        } while (place < 3);
    }
    wr8(party_may_answer, 0);
}
