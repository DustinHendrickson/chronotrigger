/* The party's gauges and menu entries: starting them, taking them back, and how long the next wait is. */
#include "ct.h"

enum { NONE = 0xFF, MEMBERS = 3, MENU_ENTRY = 7 };

enum { SERVICE_CLOSE_MENU = 2 };

/*
 * @routine C1:B3F9 BattleTakeMenuFromMember
 * WHAT IT DOES: Closes the menu of a party member who can no longer act: down, asleep, confused or stopped.
 * HOW: Only if the menu was given to him. His gauge, his entry in the menu and an item already chosen are
 * taken back, and the display closes the window.
 * WAITS: as long as the display's service does.
 * Entry: x the member; A's high byte makes the low bits of the offset of his record. Exit: nothing.
 */
void BattleTakeMenuFromMember(u16 a, u16 x)
{
    enum { DOWN = 0x80, STATE_BIT = 0x80, CANNOT_ACT = 0x86 };
    u16 record = W(LO(x), HI(a)) >> 1;
    u8 v, entry;

    if (!(rd8(fighter_down_state + record) & DOWN)) {
        v = rd8(fighter_barrier_states + record);
        v |= rd8(fighter_gear_barriers + record);
        if (!(v & STATE_BIT) && !(rd8(fighter_ailments + record) & CANNOT_ACT)) {
            return;
        }
    }
    if (rd8(member_ready + x) == 0) {
        return;
    }
    wr8(member_ready + x, 0);
    wr8(menu_member, (u8)x);
    wr16(partner_in_hand, x);
    entry = rd8(partner_in_hand);
    wr8(turn_clock_marks + x, 0);
    entry = (u8)(entry << 3);
    entry = (u8)(entry - rd8(partner_in_hand));
    wr8(member_menu_entries + entry, 0);
    BattleGfxServiceEntry(SERVICE_CLOSE_MENU);
    BattleGiveBackChosenItem();
}

/*
 * @routine C1:B70D BattleMenuNothing
 * WHAT IT DOES: Nothing. Nothing is known to reach it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleMenuNothing(void)
{
}

/*
 * @routine C1:B70E BattleGiveAllMenus
 * WHAT IT DOES: Lets all three party members act at once.
 * HOW: Marks the gauges as full and the three menu entries as open with an order given.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGiveAllMenus(void)
{
    wr8(member_ready, 0x81);
    wr8(member_ready + 1, 0x81);
    wr8(member_ready + 2, 0x81);
    wr8(member_menu_entries, 0x41);
    wr8(member_menu_entries + 7, 0x41);
    wr8(member_menu_entries + 14, 0x41);
}

/*
 * @routine C1:B725 BattleSetUpFixedOrders
 * WHAT IT DOES: Sets the menu entries of the party for a battle whose first orders are given by the game.
 * HOW: 21 bytes, three entries of 7, out of one of several tables, by the number the event gave.
 * WAITS: no.
 * Entry: A's high byte goes into the index. Exit: nothing.
 */
void BattleSetUpFixedOrders(u16 a)
{
    u16 from, i;

    wr8(command_queue, 0);
    wr8(command_queue_length, 1);
    wr8(gauge_wait_shown, 0);
    wr8(gauge_wait_shown + 1, 0);
    wr8(gauge_wait_shown + 2, 0);
    wr8(gauge_length_shown, 0x30);
    wr8(gauge_length_shown + 1, 0x30);
    wr8(gauge_length_shown + 2, 0x30);
    from = rd16(fixed_order_places + W(HI(a), rd8(fixed_orders_number) << 1));
    for (i = 0; i < MEMBERS * MENU_ENTRY; i++) {
        wr8(member_menu_entries + i, rd8(extra_layer_3_tiles + from));
        from++;
    }
}

/*
 * @routine C1:B7F2 BattleCloseAllMenus
 * WHAT IT DOES: Closes the command windows of all three party members.
 * HOW: The display's service, once for each.
 * WAITS: as long as the service does.
 * Entry: nothing. Exit: A's high byte as the last call left it.
 */
u16 BattleCloseAllMenus(void)
{
    struct r_a16_c r = { 0, false };
    u8 who;

    for (who = 0; who < MEMBERS; who++) {
        wr8(menu_member, who);
        r = BattleGfxServiceEntry(W(HI(r.a), SERVICE_CLOSE_MENU));
    }
    return r.a;
}

/*
 * @routine C1:B961 BattleCloseMenuFar
 * WHAT IT DOES: Closes one member's command window, for code in another bank.
 * HOW: The display's service.
 * WAITS: as long as the service does.
 * Entry: the member in the service's place; A's high byte goes on. Exit: A's high byte as the service left
 * it.
 */
u16 BattleCloseMenuFar(u16 a)
{
    return BattleGfxServiceEntry(W(HI(a), SERVICE_CLOSE_MENU)).a;
}

/*
 * @routine C1:BD6F BattleSpeedStatesOnWait
 * WHAT IT DOES: Shortens or lengthens a fighter's wait for the next turn by the states that change speed.
 * HOW: Bit 7 of the fourth state byte, from the state or from equipment, halves it; the slow state doubles
 * it, up to 255. It is never 0. For party members the display's two copies follow.
 * WAITS: no.
 * Entry: x the fighter. Exit: A the wait, high byte 0; y the low byte of the record's offset; carry false for
 * a party member.
 */
struct r_a16_y8_c BattleSpeedStatesOnWait(u16 x)
{
    enum { FAST = 0x80, SLOW = 0x20 };
    u16 record = W(LO(x), HI(x)) >> 1;
    struct r_a16_y8_c r;
    u8 v;

    v = rd8(fighter_help_states + record);
    v |= rd8(fighter_gear_help + record);
    if (v & FAST) {
        wr8(turn_waits + x, rd8(turn_waits + x) >> 1);
    }
    if (rd8(fighter_ailments + record) & SLOW) {
        v = rd8(turn_waits + x);
        wr8(turn_waits + x, (v & 0x80) ? 0xFF : (u8)(v << 1));
    }
    v = rd8(turn_waits + x);
    if (v == 0) {
        v = 1;
        wr8(turn_waits + x, v);
    }
    r.c = x >= MEMBERS;
    if (!r.c) {
        v = rd8(turn_waits + x);
        wr8(gauge_wait_shown + x, v);
        wr8(gauge_length_shown + x, v);
    }
    r.a = v;
    r.y = LO(record);
    return r;
}

/*
 * Starts one member's wait after a tech: the usual one, and tenths of it more by a number out of a table.
 * `high` and the result are A's high byte.
 */
static u8 start_wait(u8 high, u8 slot, u32 extras, bool leader)
{
    u16 who = W(high, rd8(member_place_of + W(high, slot)));
    struct r_a16_c r;
    u16 a = 0, tech, extra, sum;
    u8 wait;
    bool c = true;

    wr8(member_ready + who, 1);
    wr8(member_ready + who, 0);
    wr8(turn_waits + who, rd8(usual_turn_waits + who));
    BattleSpeedStatesOnWait(who);
    tech = rd8(turn_action);
    extra = rd8(extras + tech);
    extra = leader ? extra >> 4 : extra & 0x0F;
    wait = rd8(turn_waits + who);
    if (wait != 0xFF) {
        wr16(battle_factor_or_dividend, extra);
        wr16(battle_factor_or_divisor, rd8(turn_waits + who));
        r = BattleMultiply(false);
        wr16(battle_factor_or_dividend, rd16(battle_product_or_quotient));
        if (!leader) {
            wr16(battle_factor_or_divisor, 10);
        }
        a = BattleDivide(r.c);
        sum = rd8(battle_product_or_quotient);
        sum = (u16)(sum + rd8(turn_waits + who));
        c = sum > 0xFF;
        wait = c ? 0xFF : (u8)sum;
        wr8(turn_waits + who, wait);
    }
    if (!leader) {
        wr8(gauge_wait_shown + who, wait);
    }
    wr8(gauge_length_shown + who, wait);
    if (rd8(turn_clock_marks + who) != 0) {
        wr8(turn_clock_marks + who, 1);
        wr8(member_ready + who, 0);
        wr16(battle_factor_or_divisor, who);
        wr16(battle_factor_or_dividend, MENU_ENTRY);
        BattleMultiply(c);
        wr8(member_menu_entries + rd16(battle_product_or_quotient), 0);
        a = 0;
    }
    return HI(a);
}

/*
 * @routine C1:BDB3 BattleRestartGaugesAfterTech
 * WHAT IT DOES: Ends the turn of everybody who took part in a tech: orders forgotten, menus shut, gauges from
 * 0.
 * HOW: Each one's wait is the usual one plus some tenths of it, as the tech's tables say: a number for the
 * first and second in one byte, for the third in another. For the first the 10 to divide by is not stored:
 * the product routine leaves 0 there, the division gives 0, and his wait is never longer than usual. The
 * display's second copy of the wait is not written for him either.
 * WAITS: no.
 * Entry: the tech and who takes part. Exit: nothing.
 */
void BattleRestartGaugesAfterTech(void)
{
    u16 slot = rd8(tech_characters), order;
    u8 high, v;

    v = rd8(member_place_of + slot);
    order = rd16(member_order_places + (u8)(v << 1));
    wr8(battle_work_first + order, 0);
    wr8(figure_page_byte + order, 0);
    wr8(battle_work_fighter + order, 0);
    wr8(battle_work_fighter + 1 + order, 0);
    wr8(battle_work_item + order, 0);
    high = start_wait(0, rd8(tech_characters), two_member_waits, true);
    v = rd8(tech_characters + 1);
    if (v == NONE) {
        return;
    }
    high = start_wait(high, v, two_member_waits, false);
    v = rd8(tech_characters + 2);
    if (v == NONE) {
        return;
    }
    start_wait(high, v, third_member_waits, false);
}
