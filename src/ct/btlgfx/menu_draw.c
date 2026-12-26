/* Drawing what the battle menu shows: the panel with the command windows, or the tech window with
   the costs of the tech the hand is at. */
#include "ct.h"

enum { LEVEL_COMMANDS = 0, LEVEL_TECHS = 1, NOBODY = 0x80, BLANK = 0xFF, ROW = 0x40 };

/* Prints the magic points of one member in the tech window's lower lines. A cell is two bytes. */
static void put_points(u32 points, u32 at, u16 *a)
{
    wr16(number_to_print, rd16(points));
    *a = BattleGfxTwoDigits();
    BattleGfxBlankZeros();
    wr8(at, rd8(printed_digits + 2));
    wr8(at + 2, rd8(printed_digits + 3));
}

/* A member's share of a tech's cost, two places wide; a 0 at the front is left out and the other
   digit moves up. A cost with its top bit set is none. Changes the carry only if it prints. */
static void put_cost(u32 cost, u32 at, u16 *a, bool *c)
{
    enum { DIGIT_ZERO = 0x73 };
    u8 points = rd8(cost);
    u8 tens;

    if (points & 0x80) {
        return;
    }
    wr16(number_to_print, W(HI(*a), points));
    *a = BattleGfxTwoDigits();
    tens = rd8(printed_digits + 2);
    *c = tens >= DIGIT_ZERO;
    if (tens == DIGIT_ZERO) {
        wr8(at + 2, BLANK);
        wr8(at, rd8(printed_digits + 3));
    } else {
        wr8(at, tens);
        wr8(at + 2, rd8(printed_digits + 3));
    }
}

/* The commands' level: the panel with its windows. */
static struct r_a16_c draw_commands(u16 a)
{
    u8 window = rd8(active_window);
    bool c;

    if (window != rd8(drawn_window)) {
        wr8(drawn_window, window);
        BattleGfxClearWindowLayer();
        c = BattleGfxDrawPanel();
    } else {
        struct r_a16_c refreshed = BattleGfxRefreshPanel(W(HI(a), window), true);

        a = refreshed.a;
        c = refreshed.c;
        if (rd8(command_hand_redraw) != 0 && !(rd8(active_window) & NOBODY)) {
            c = BattleGfxPlaceCommandHand(a);
        }
    }
    if (rd8(active_menu_member) & NOBODY) {
        c = BattleGfxClearWindowLayer().c;
    }
    a = BattleGfxAskPanelMap();
    inc8(panel_map_changed);
    BattleGfxTechDone();
    return (struct r_a16_c){ a, c };
}

/*
 * @routine C1:0C2D BattleGfxDrawMenu
 * WHAT IT DOES: Draws what the battle menu shows at its present level.
 * HOW: At the level of commands the whole panel is drawn when the active window has changed;
 * otherwise only its numbers, and the hand if asked for. At the level of techs the visible part of
 * the list is copied out of its buffer, "MP" and two strokes are put at the right, then each
 * member's magic points and, beside them, what the tech at the hand would cost him. The tech's
 * seven bytes are kept for when it is picked. The hand is drawn unless a target is being picked,
 * and the tech's explanation if the help line is on. The items' level draws nothing here. In the
 * end the transfer to video memory is asked for.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the high byte of A and the carry as the last thing done leaves
 * them.
 */
struct r_a16_c BattleGfxDrawMenu(u16 a)
{
    struct r_a16_c found = BattleGfxFindFighter(W(HI(a), rd8(active_menu_member)));
    u8 level = rd8(open_window_kind);
    u16 at, i, row;
    bool c;
    u8 tech, line, sum;

    a = found.a;
    if (level == LEVEL_COMMANDS) {
        if (rd8(open_window_kind) != LEVEL_COMMANDS) {
            BattleGfxTechDone();
            return found;
        }
        return draw_commands(a);
    }
    if (level != LEVEL_TECHS) {
        BattleGfxTechDone();
        return (struct r_a16_c){ a, true };
    }

    a = BattleGfxCheckTechs(a);
#if JP
    at = W(HI(a), rd8(tech_list_tops + W(HI(a), rd8(active_menu_member))));
    at = BattleGfxTimes128(at);
#else
    BattleGfxBuildTechList(a);
    at = 0;
#endif
    for (i = 0; i != 6 * ROW; i += 2) {
        wr8(shown_list_map + i, rd8(list_window_map + at));
        at += 2;
    }
    at = 0;
    i = 0;
    wr16(gfx_work_1, 0);
    do {
        wr8(gfx_work_1 + 1, 0);
        do {
            wr8(shown_list_map + 42 + i, rd8(tech_window_side + at));
            at++;
            i += 2;
            inc8(gfx_work_1 + 1);
        } while (rd8(gfx_work_1 + 1) != 9);
        i = (u16)(i + ROW - 18);
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != 6);

    a = 0;
    for (i = 0; i != 3; i++) {
        row = i * 2 * ROW;
        if (rd8(fighter_present + i) != 0) {
            put_points(fighter_mp + i * 0x80, shown_list_map + 112 + row, &a);
            wr8(shown_list_map + 122 + row, BLANK);
            wr8(shown_list_map + 124 + row, BLANK);
        } else {
            wr8(shown_list_map + 118 + row, BLANK);
        }
    }

    at = W(HI(a), rd8(active_menu_member));
    wr8(byte_product, rd8(tech_list_starts + at));
    line = rd8(tech_list_tops + at);
#if JP
    sum = (u8)(line << 1);
    c = (line & 0x80) != 0;             /* the shift's carry goes into the sum */
#else
    sum = line;
    c = false;
#endif
    sum = add8(sum, rd8(tech_window_hands + at), &c);
    sum = (u8)(sum + rd8(byte_product));
    tech = rd8(tech_list_places + W(HI(a), sum));
    if (tech == 0xFF) {
        c = true;
        wr8(shown_list_map + 250, BLANK);
        wr8(shown_list_map + 252, BLANK);
        for (i = 0; i != 7; i++) {
            wr8(tech_at_hand + i, 0xFF);
        }
    } else {
        u8 low;

        wr8(gfx_work_1, tech);
        i = W(HI(a), rd8(active_menu_member) << 1);
        wr8(byte_product, rd8(tech_record_starts + i));
        wr8(byte_product + 1, rd8(tech_record_starts + 1 + i));
        i = W(HI(a), rd8(gfx_work_1));
        wr8(gfx_work_1, rd8(tech_record_offsets + i));
        c = false;
        low = rd8(byte_product);
        wr8(byte_product, add8(low, rd8(gfx_work_1), &c));
        wr8(byte_product + 1, add8(rd8(byte_product + 1), 0, &c));
        at = rd16(byte_product);
        for (i = 0; i != 7; i++) {
            wr8(tech_at_hand + i, rd8(battle_tech_records + at + i));
        }
        put_cost(tech_at_hand + 3, shown_list_map + 122, &a, &c);
        put_cost(tech_at_hand + 5, shown_list_map + 250, &a, &c);
        put_cost(tech_at_hand + 6, shown_list_map + 378, &a, &c);
    }

    wr8(gfx_work_1, rd8(tech_window_hands + W(HI(a), rd8(active_menu_member))));
    BattleGfxClearTechHand();
    if (rd8(picking_target) == 0) {
        line = rd8(gfx_work_1);
        c = (line & 0x80) != 0;
        at = rd16(tech_hand_cells + W(HI(a), line << 1));
        a = 0;
        wr8(shown_list_map + at, 0x60);
        wr8(shown_list_map + 2 + at, 0x61);
        wr8(shown_list_map + 64 + at, 0x62);
        wr8(shown_list_map + 66 + at, 0x63);
    }
    if (rd8(help_window_setting) & 0x80) {
        struct r_a16_c shown = BattleGfxTechHelpEntry(W(HI(a), rd8(tech_at_hand)), c);

        c = shown.c;
    }
    a = BattleGfxAskSpareMap();
    if (rd8(tech_frame_wanted) != 0) {
        a = 0;
        for (i = 0; i != 6 * ROW; i++) {
            wr8(lower_window_map + i, rd8(tech_window_frame + i));
        }
        c = true;
        inc8(panel_map_changed);
        wr8(tech_frame_wanted, 0);
    }
    BattleGfxTechDone();
    return (struct r_a16_c){ a, c };
}
