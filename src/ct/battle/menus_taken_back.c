/* Taking the menu away from party members whom partners need for a technique, or who can no longer act. */
#include "ct.h"

enum { NOBODY_PICKED = 0xFF };

/* The place of the member's entry among the menus: 7 bytes for each. */
static u8 menu_entry(void)
{
    u8 place = (u8)(rd8(partner_in_hand) << 3);
    return (u8)(place - rd8(partner_in_hand));
}

/* Gives back an item he had picked and empties his menu entry. */
static void empty_entry(void)
{
    u8 entry = menu_entry();

    BattleFarReturnItem();
    wr8(member_menu_entries + entry, 0);
    wr8(member_menu_entries + 1 + entry, 0);
    wr8(member_menu_entries + 5 + entry, NOBODY_PICKED);
}

/* Starts his wait again from its full length. Hands back that length. */
static u8 restart_wait(u8 member)
{
    u8 wait = rd8(usual_turn_waits + member);

    wr8(turn_waits + member, wait);
    wr8(gauge_wait_shown + member, wait);
    wr8(gauge_length_shown + member, wait);
    wr8(member_ready + member, 0);
    wr8(turn_clock_marks + member, 0);
    return wait;
}

/*
 * @routine FD:A8A5 BattleCanTakePart
 * WHAT IT DOES: Tells whether a fighter can take part in a technique with others.
 * HOW: He cannot when he has fallen, is berserk, stopped, asleep or confused.
 * WAITS: no.
 * Entry: A the fighter. Exit: the answer in its place, 0 for yes and 1 for no; A only its high byte.
 */
u16 BattleCanTakePart(u16 a)
{
    u16 record = W(LO(a), HI(a)) >> 1;
    bool able = false;

    wr8(fighter_cannot_act, 0);
    if (!(rd8(fighter_down_state + record) & 0x80)) {
        u8 states = rd8(fighter_barrier_states + record);
        states |= rd8(fighter_gear_barriers + record);
        if (!(states & 0x80)) {
            able = (rd8(fighter_ailments + record) & 0x86) == 0;
        }
    }
    if (!able) {
        wr8(fighter_cannot_act, 1);
    }
    return 0;
}

/*
 * @routine FD:A8CE BattlePartnerActed
 * WHAT IT DOES: Takes the menu and the turn from a member who has just acted as a partner.
 * HOW: An item he had picked is given back, his entry among the menus is emptied, and he waits again.
 * WAITS: no.
 * Entry: the member in his place. Exit: nothing.
 */
void BattlePartnerActed(void)
{
    empty_entry();
    (void)restart_wait(rd8(partner_in_hand));
}

/*
 * @routine FD:A8FE BattlePartnerActedClose
 * WHAT IT DOES: The same for a member whose menu is open, and has the display close it.
 * HOW: Without an open menu nothing is done.
 * WAITS: as long as the display's service for closing a menu does.
 * Entry: the member in his place. Exit: A only its high byte.
 */
u16 BattlePartnerActedClose(void)
{
    u8 member = rd8(partner_in_hand);

    if (rd8(member_ready + member) == 0) {
        return 0;
    }
    empty_entry();
    member = rd8(partner_in_hand);
    wr8(menu_member, member);
    return BattleCloseMenuFar(restart_wait(member));
}

/*
 * @routine FD:A93C BattlePartnersActed
 * WHAT IT DOES: Takes the menu and the turn from every member who took part in the technique.
 * HOW: Three marks, one for each member.
 * WAITS: no.
 * Entry: the marks. Exit: nothing.
 */
void BattlePartnersActed(void)
{
    if (rd8(members_to_withdraw) != 0) {
        wr8(partner_in_hand, 0);
        BattlePartnerActed();
    }
    if (rd8(members_to_withdraw + 1) != 0) {
        wr8(partner_in_hand, 1);
        BattlePartnerActed();
    }
    if (rd8(members_to_withdraw + 2) != 0) {
        wr8(partner_in_hand, 2);
        BattlePartnerActed();
    }
}

/*
 * @routine FD:A95F BattlePartnersActedClose
 * WHAT IT DOES: The same, but only for those whose menu is open, and has the display close it.
 * HOW: Three marks, one for each member.
 * WAITS: as long as the display's service for closing a menu does.
 * Entry: the marks; A only its high byte. Exit: A only its high byte.
 */
u16 BattlePartnersActedClose(u16 a)
{
    if (rd8(members_to_withdraw) != 0) {
        wr8(partner_in_hand, 0);
        a = BattlePartnerActedClose();
    }
    if (rd8(members_to_withdraw + 1) != 0) {
        wr8(partner_in_hand, 1);
        a = BattlePartnerActedClose();
    }
    if (rd8(members_to_withdraw + 2) != 0) {
        wr8(partner_in_hand, 2);
        a = BattlePartnerActedClose();
    }
    return a;
}
