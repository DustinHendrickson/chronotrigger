/* Small services on the fighters' and items' records: an item handed back, a number's digits, a fallen
   enemy. */
#include "ct.h"

/*
 * @routine CF:FAE2 BattleGfxHandItemBack
 * WHAT IT DOES: Puts an item that was held for a party member back in the item list, with one more of it if
 * the list has it already.
 * HOW: Takes the last member that has one waiting, one a call. The list has 256 entries of five bytes; the
 * fourth is the count and stops at 99. An item not in the list goes, with its whole record, to the first
 * empty entry; with none empty it would land after the list's end. If the item window is open for somebody it
 * is marked to be drawn again.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); c, handed back when nothing waits. Exit: a, high byte 0, or as it came
 * when nothing waits; c, from the last compare.
 */
struct r_a16_c BattleGfxHandItemBack(u16 a, bool c)
{
    enum { MEMBERS = 3, ENTRY = 5, LIST_BYTES = 0x0500, MOST = 99, ITEM_WINDOW = 2 };
    u16 member = MEMBERS - 1;
    u16 held;
    u16 at;
    u16 from;
    u8 count;

    while (rd8(member_holds_item + member) == 0) {
        if (member == 0) {
            return (struct r_a16_c){ a, c };
        }
        member--;
    }
    wr16(gfx_work_1, member);
    held = (u16)((a & 0xFF00) | (u8)(member << 3));
    wr16(gfx_work_4, held);
    wr8(gfx_work_3, rd8(member_held_item + held));

    for (at = 0; at != LIST_BYTES; at += ENTRY) {
        if (rd8(held_items + at) == rd8(gfx_work_3)) {
            break;
        }
    }
    if (at != LIST_BYTES) {
        count = (u8)(rd8(held_items + 3 + at) + 1);
        c = count > MOST;
        if (!c) {
            wr8(held_items + 3 + at, count);
        }
    } else {
        for (at = 0; at != LIST_BYTES; at += ENTRY) {
            if (rd8(held_items + at) == 0) {
                break;
            }
        }
        /* The last compare was with the list's end: before it, unless no entry or the first one was looked
           at. */
        c = at == 0 || at == LIST_BYTES;
        wr8(gfx_work_2, ENTRY);
        from = held;
        do {
            wr8(held_items + at, rd8(member_held_item + from));
            from++;
            at++;
        } while (dec8(gfx_work_2) != 0);
    }

    wr8(member_holds_item + rd16(gfx_work_1), 0);
    held = rd16(gfx_work_4);
    wr8(member_held_item + held, 0);
    wr8(member_held_item + 1 + held, 0);
    wr8(member_held_item + 2 + held, 0);
    wr8(member_held_item + 3 + held, 0);
    wr8(member_held_item + 4 + held, 0);
    if ((rd8(active_menu_member) & 0x80) == 0) {
        count = rd8(open_window_kind);
        c = count >= ITEM_WINDOW;
        if (count == ITEM_WINDOW) {
            inc8(item_window_redraw);
        }
    }
    return (struct r_a16_c){ 0, c };
}

/*
 * @routine CF:FD9E BattleGfxFindFighter
 * WHAT IT DOES: Finds a fighter's battle record, with the hit points and all that counts in the fight.
 * HOW: A table of pointers by the fighter's number.
 * WAITS: no.
 * Entry: a, the fighter, all 16 bits. Exit: the pointer in its scratch place; a, high byte 0; c, the number's
 * top bit.
 */
struct r_a16_c BattleGfxFindFighter(u16 a)
{
    u16 record = rd16(battler_record_places + (u16)(a << 1));

    wr16(battle_record_offset, record);
    return (struct r_a16_c){ 0, (a & 0x8000) != 0 };
}

/* How often a power of ten goes into the number. Leaves the number one power below 0. */
static u16 count_power(u16 power)
{
    u16 times = 0;
    u16 number;

    for (;;) {
        number = rd16(number_to_print);
        wr16(number_to_print, (u16)(number - power));
        if (number < power) {
            return times;
        }
        times++;
    }
}

/*
 * @routine CF:FDAD BattleGfxNumberTiles
 * WHAT IT DOES: Turns a number into its four digits, as sprite tiles.
 * HOW: Takes away thousands, hundreds and tens, counting, and looks the digits up in a table of tiles. The
 * number's place is used up. A number over 9,999 would read past the table's ten digits.
 * WAITS: no.
 * Entry: the number in its place. Exit: a, high byte 0; the four tiles, thousands first.
 */
u16 BattleGfxNumberTiles(void)
{
    enum { THOUSAND = 1000, HUNDRED = 100, TEN = 10 };
    u16 thousands;
    u16 hundreds;
    u16 tens;
    u16 ones;

    thousands = count_power(THOUSAND);
    wr16(number_to_print, (u16)(rd16(number_to_print) + THOUSAND));
    hundreds = count_power(HUNDRED);
    wr16(number_to_print, (u16)(rd16(number_to_print) + HUNDRED));
    tens = count_power(TEN);
    ones = (u16)(rd16(number_to_print) + TEN);

    wr8(printed_digits + 3, rd8(panel_digit_tiles + ones));
    wr8(printed_digits + 2, rd8(panel_digit_tiles + tens));
    wr8(printed_digits + 1, rd8(panel_digit_tiles + hundreds));
    wr8(printed_digits, rd8(panel_digit_tiles + thousands));
    return ones & 0xFF00;
}

/*
 * @routine CF:FE20 BattleGfxRemoveFallen
 * WHAT IT DOES: Takes enemies that have been defeated out of the picture.
 * HOW: Each enemy marked as fallen is marked as gone and stops walking. If its sprites still have their
 * priority and it is not one that stays lying there, its palette is copied to a spare one, of the picture and
 * of the colours kept back, it is given that spare palette, and the routine that lets it dissolve is run.
 * Hidden enemies are only taken out.
 * WAITS: only in the routine for dissolving.
 * Entry: a, high byte used (0 in use). Exit: a, high byte 0 after an enemy dissolved, else as it came; c,
 * always set.
 */
struct r_a16_c BattleGfxRemoveFallen(u16 a)
{
    enum { FIRST_ENEMY = 3, LAST_ENEMY = 10, SPARE_PALETTE = 8, PALETTE_BYTES = 0x18, STAYS = 0x40 };
    u16 high = a & 0xFF00;
    u16 enemy;
    u16 record;
    u16 from;
    u16 to;
    u8 value;

    for (enemy = LAST_ENEMY; enemy >= FIRST_ENEMY; enemy--) {
        if (rd8(enemy_defeated + enemy) == 0) {
            continue;
        }
        if (rd8(fighter_hidden + enemy) == 0) {
            inc8(fighter_is_out + enemy);
            wr8(enemy_defeated + enemy, 0);
            wr8(enemy_walk_pauses + 5 + enemy, 0);
            if (rd8(battler_priorities + enemy) != 0) {
                value = (u8)((enemy - FIRST_ENEMY) << 2);
                wr8(gfx_work_1, value);
                value = (u8)(value << 1);
                record = (u16)(high | (u8)(value + rd8(gfx_work_1)));
                if (rd8(battle_enemy_records + 7 + record) & STAYS) {
                    continue;
                }
                from = (u16)(high | (u8)(rd8(battler_palettes + enemy) << 4));
                wr8(battler_palettes + enemy, SPARE_PALETTE);
                wr16(gfx_work_2, enemy);
                to = 0;
                wr8(gfx_work_1, PALETTE_BYTES);
                do {
                    value = rd8(shown_sprite_palettes + 2 + from);
                    wr8(shown_sprite_palettes + 130 + to, value);
                    wr8(sprite_palettes + 130 + to, value);
                    from++;
                    to++;
                } while (dec8(gfx_work_1) != 0);
                high = BattleGfxDissolveEntry(rd8(gfx_work_2)) & 0xFF00;
            }
        }
        wr8(fighter_present + enemy, 0);
    }
    return (struct r_a16_c){ high, true };
}
