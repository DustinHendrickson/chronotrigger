/* Event commands for menus, items and money, and for the hit and magic points of the party. */
#include "ct.h"

/* The services the battle bank offers for items and money, by number. */
enum { SERVICE_HAS_ITEM, SERVICE_ADD_ITEM, SERVICE_REMOVE_ITEM, SERVICE_HAS_MONEY, SERVICE_ADD_MONEY,
       SERVICE_REMOVE_MONEY };

/* The services of the menu bank that are used here. */
enum { SERVICE_FILL_HIT_POINTS = 6, SERVICE_FILL_MAGIC_POINTS = 7, SERVICE_MARK_SAVE = 8,
       SERVICE_COUNT_ITEM = 12 };

enum { MENU_WANTED = 0x40 };

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

static struct r_x16_y8_c result(u16 at, u8 last_y, bool more)
{
    return (struct r_x16_y8_c){ at, last_y, more };
}

/* One of the script's own variables. */
static u32 variable(u8 number)
{
    return event_script_variables + (u16)(number * 2);
}

/*
 * The end of a condition. The place kept is that of the byte that says how far to go when the condition
 * does not hold, counted from that byte itself; when it holds the script goes on right after it.
 */
static u16 go_on_if(bool holds)
{
    u16 at = rd16(script_position_kept);

    if (holds) {
        return (u16)(at + 1);
    }
    wr16(field_scratch_word, rd8(script_data + at));
    return (u16)(at + rd16(field_scratch_word));
}

/*
 * @routine C0:3757 EventOpenMenu
 * WHAT IT DOES: Event command $C8: opens one of the menu screens, such as a shop or the naming of somebody,
 * and waits until it is left again.
 * HOW: Notes which one and sets a flag for the main loop; when the screen has been left another flag is
 * set, which this command clears.
 * WAITS: for the menu, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventOpenMenu(u16 y)
{
    if (rd8(field_requests) & MENU_WANTED) {
        return (struct r_x16_c){ y, false };
    }
    if (rd8(field_requests_done) & MENU_WANTED) {
        clear8(field_requests_done, MENU_WANTED);
        return (struct r_x16_c){ (u16)(y + 2), true };
    }
    wr8(script_menu_wanted, operand(y, 1));
    set8(field_requests, MENU_WANTED);
    clear8(field_requests_done, MENU_WANTED);
    return (struct r_x16_c){ y, false };
}

/*
 * @routine C0:3780 EventIfItem
 * WHAT IT DOES: Event command $C9: goes on if the party has an item, and jumps ahead if not.
 * HOW: The battle bank is asked; it hands back 0 for no.
 * WAITS: no.
 * Entry: y = the command. Exit: x = where the script goes on, y's low byte = the item, carry set.
 */
struct r_x16_y8_c EventIfItem(u16 y)
{
    u8 item = operand(y, 1);
    u8 held;

    wr16(script_position_kept, (u16)(y + 2));
    held = BattleGiveOutside(SERVICE_HAS_ITEM, item);
    return result(go_on_if(held != 0), item, true);
}

/*
 * @routine C0:37B1 EventAddItem
 * WHAT IT DOES: Event command $CA: gives the party an item.
 * HOW: The item's number is in the command; the common part does the rest.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte = the item, carry set.
 */
struct r_x16_y8_c EventAddItem(u16 y)
{
    u8 item = operand(y, 1);

    wr16(script_position_kept, (u16)(y + 2));
    return EventGiveItem(item);
}

/*
 * @routine C0:37BC EventGiveItem
 * WHAT IT DOES: The common part of the two commands that give an item.
 * HOW: The battle bank's service adds one to those the party has.
 * WAITS: no.
 * Entry: a = the item; the next command's place is kept. Exit: x = the next command, y's low byte = the
 * item, carry set.
 */
struct r_x16_y8_c EventGiveItem(u16 a)
{
    (void)BattleGiveOutside(SERVICE_ADD_ITEM, a);
    return result(rd16(script_position_kept), LO(a), true);
}

/*
 * @routine C0:37C7 EventAddItemByVariable
 * WHAT IT DOES: Event command $C7: gives the party the item whose number is in one of the script's variables.
 * HOW: Reads the variable and goes on like the command with a number.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte = the item, carry set.
 */
struct r_x16_y8_c EventAddItemByVariable(u16 y)
{
    u8 number = operand(y, 1);

    wr16(script_position_kept, (u16)(y + 2));
    return EventGiveItem(rd8(variable(number)));
}

/*
 * @routine C0:37E3 EventRemoveItem
 * WHAT IT DOES: Event command $CB: takes an item from the party.
 * HOW: The battle bank's service takes one from those the party has.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte = the item, carry set.
 */
struct r_x16_y8_c EventRemoveItem(u16 y)
{
    u8 item = operand(y, 1);

    wr16(script_position_kept, (u16)(y + 2));
    (void)BattleGiveOutside(SERVICE_REMOVE_ITEM, item);
    return result(rd16(script_position_kept), item, true);
}

/*
 * @routine C0:37F9 EventCountItem
 * WHAT IT DOES: Event command $D7: writes how many of an item the party has into one of the script's
 * variables.
 * HOW: The menu bank counts them.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it, carry set.
 */
struct r_x16_y8_c EventCountItem(u16 y)
{
    u8 item = operand(y, 1);
    struct r_a16_x8_y8 count;
    u16 at;
    u8 number;

    wr16(script_position_kept, (u16)(y + 2));
    count = MenuFieldHelperEntry(SERVICE_COUNT_ITEM, item, (u8)y);
    wr8(field_scratch_word, LO(count.a));
    at = rd16(script_position_kept);
    number = rd8(script_data + at);
    wr8(variable(number), rd8(field_scratch_word));
    at = rd16(script_position_kept);
    return result((u16)(at + 1), count.y, true);
}

/* The amount of money in a command; the place after it is kept. */
static u16 take_amount(u16 command)
{
    u16 amount = rd16(script_data + (u16)(command + 1));

    wr16(script_position_kept, (u16)(command + 3));
    return amount;
}

/*
 * @routine C0:3827 EventIfMoney
 * WHAT IT DOES: Event command $CC: goes on if the party has at least so much money, and jumps ahead if not.
 * HOW: The battle bank is asked; it hands back 0 for no.
 * WAITS: no.
 * Entry: y = the command. Exit: x = where the script goes on, y = the amount's low byte, carry set.
 */
struct r_x16_y8_c EventIfMoney(u16 y)
{
    u16 amount = take_amount(y);
    u8 enough = BattleGiveOutside(SERVICE_HAS_MONEY, amount);

    return result(go_on_if(enough != 0), LO(amount), true);
}

/*
 * @routine C0:385B EventAddMoney
 * WHAT IT DOES: Event command $CD: gives the party money.
 * HOW: The battle bank's service adds it.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = the amount's low byte, carry set.
 */
struct r_x16_y8_c EventAddMoney(u16 y)
{
    u16 amount = take_amount(y);

    (void)BattleGiveOutside(SERVICE_ADD_MONEY, amount);
    return result(rd16(script_position_kept), LO(amount), true);
}

/*
 * @routine C0:3874 EventRemoveMoney
 * WHAT IT DOES: Event command $CE: takes money from the party.
 * HOW: The battle bank's service subtracts it.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y = the amount's low byte, carry set.
 */
struct r_x16_y8_c EventRemoveMoney(u16 y)
{
    u16 amount = take_amount(y);

    (void)BattleGiveOutside(SERVICE_REMOVE_MONEY, amount);
    return result(rd16(script_position_kept), LO(amount), true);
}

/*
 * @routine C0:3E5C EventRestoreAll
 * WHAT IT DOES: Event command $F8: fills up everybody's hit points and magic points.
 * HOW: Two services of the menu bank, one after the other.
 * WAITS: no.
 * Entry: y = the command; a's high byte and x go on to the service. Exit: x = the next command, y's low byte.
 */
struct r_x16_y8 EventRestoreAll(u16 a, u8 x, u16 y)
{
    struct r_a16_x8_y8 r;

    y++;
    wr16(script_position_kept, y);
    r = MenuFieldHelperEntry(W(HI(a), SERVICE_FILL_HIT_POINTS), x, (u8)y);
    return EventCallMenuService(W(HI(r.a), SERVICE_FILL_MAGIC_POINTS), r.x, r.y);
}

/*
 * @routine C0:3E67 EventCallMenuService
 * WHAT IT DOES: Calls a service of the menu bank and goes on with the script.
 * HOW: The next command's place was kept by who came here.
 * WAITS: no.
 * Entry: a = the service, x and y go on to it. Exit: x = the next command, y as the service leaves it.
 */
struct r_x16_y8 EventCallMenuService(u16 a, u8 x, u8 y)
{
    struct r_a16_x8_y8 r = MenuFieldHelperEntry(a, x, y);

    return (struct r_x16_y8){ rd16(script_position_kept), r.y };
}

/*
 * @routine C0:3E6E EventRestoreHitPoints
 * WHAT IT DOES: Event command $F9: fills up everybody's hit points.
 * HOW: A service of the menu bank.
 * WAITS: no.
 * Entry: y = the command; a's high byte and x go on to the service. Exit: x = the next command, y's low byte.
 */
struct r_x16_y8 EventRestoreHitPoints(u16 a, u8 x, u16 y)
{
    y++;
    wr16(script_position_kept, y);
    return EventCallMenuService(W(HI(a), SERVICE_FILL_HIT_POINTS), x, (u8)y);
}

/*
 * @routine C0:3E75 EventRestoreMagicPoints
 * WHAT IT DOES: Event command $FA: fills up everybody's magic points.
 * HOW: A service of the menu bank.
 * WAITS: no.
 * Entry: y = the command; a's high byte and x go on to the service. Exit: x = the next command, y's low byte.
 */
struct r_x16_y8 EventRestoreMagicPoints(u16 a, u8 x, u16 y)
{
    y++;
    wr16(script_position_kept, y);
    return EventCallMenuService(W(HI(a), SERVICE_FILL_MAGIC_POINTS), x, (u8)y);
}

/*
 * @routine C0:3E7C EventMarkSaveMemory
 * WHAT IT DOES: Event command $FF $9F: sets a mark in the cartridge's save memory.
 * HOW: A service of the menu bank writes $FF to a place outside the saved games.
 * WAITS: no.
 * Entry: y = the command; a's high byte and x go on to the service. Exit: x = the next command, y's low byte.
 */
struct r_x16_y8 EventMarkSaveMemory(u16 a, u8 x, u16 y)
{
    y = (u16)(y + 2);
    wr16(script_position_kept, y);
    return EventCallMenuService(W(HI(a), SERVICE_MARK_SAVE), x, (u8)y);
}
