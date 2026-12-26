/* Whether the partners of a double or triple tech that waits can still take part. */
#include "ct.h"

enum { NONE = 0xFF, NOBODY = 0x0F, MEMBERS = 3 };

/*
 * The partners of one member's waiting order that are among `first` and `second`, each with a place of his
 * own to be noted in.
 */
static void note_partner(u8 who, u8 first, u32 first_place, u8 second, u32 second_place)
{
    if (who == first) {
        wr8(first_place, who);
    } else if (who == second) {
        wr8(second_place, who);
    }
}

/*
 * If anybody of a group of three cannot act, marks the whole group: the one the group belongs to and those of
 * the two others who are in it. `a` and the result are A as it goes along.
 */
static u16 check_group(u32 group, u32 own_mark, u32 second_mark, u32 third_mark)
{
    u16 i, a = 0;
    u8 who;

    for (i = 0; i < MEMBERS; i++) {
        who = rd8(group + i);
        a = W(HI(a), who);
        if (!(who & 0x80)) {
            a = BattleCanTakePart(a);
            if (rd8(fighter_cannot_act) != 0) {
                wr8(own_mark, 1);
                if (!(rd8(group + 1) & 0x80)) {
                    wr8(second_mark, 1);
                }
                if (!(rd8(group + 2) & 0x80)) {
                    wr8(third_mark, 1);
                }
                break;
            }
        }
    }
    return a;
}

/*
 * @routine C1:B575 BattleDropOrdersWithoutPartner
 * WHAT IT DOES: Takes orders back from members who wait for a shared tech whose partner can no longer act.
 * HOW: Three groups of three are made, one for each member: himself and the partners his menu entry names,
 * two in the halves of one byte. If anybody in a group is down, asleep, confused or stopped, everybody in it
 * is marked, and a routine elsewhere takes the marked ones' menus and orders back. A member without partners
 * is checked too.
 * WAITS: as long as closing the menus does.
 * Entry: the menu entries. Exit: A's high byte as the last call left it.
 */
u16 BattleDropOrdersWithoutPartner(void)
{
    u16 i, a;

    for (i = 0; i < 9; i++) {
        wr8(order_groups + i, NONE);
    }
    wr8(order_groups, 0);
    wr8(order_groups + 3, 1);
    wr8(order_groups + 6, 2);
    wr8(members_to_withdraw, 0);
    wr8(members_to_withdraw + 1, 0);
    wr8(members_to_withdraw + 2, 0);
    note_partner(rd8(member_menu_entries + 5) & NOBODY, 1, order_groups + 1, 2, order_groups + 2);
    note_partner(rd8(member_menu_entries + 12) & NOBODY, 0, order_groups + 5, 2, order_groups + 4);
    note_partner(rd8(member_menu_entries + 19) & NOBODY, 0, order_groups + 7, 1, order_groups + 8);
    note_partner(rd8(member_menu_entries + 5) >> 4, 1, order_groups + 1, 2, order_groups + 2);
    note_partner(rd8(member_menu_entries + 12) >> 4, 0, order_groups + 5, 2, order_groups + 4);
    note_partner(rd8(member_menu_entries + 19) >> 4, 0, order_groups + 7, 1, order_groups + 8);
    check_group(order_groups, members_to_withdraw, members_to_withdraw + 1, members_to_withdraw + 2);
    check_group(order_groups + 3, members_to_withdraw + 1, members_to_withdraw + 2, members_to_withdraw);
    a = check_group(order_groups + 6, members_to_withdraw + 2, members_to_withdraw, members_to_withdraw + 1);
    return BattlePartnersActedClose(a);
}
