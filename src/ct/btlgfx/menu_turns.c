/* The battle menu's part of each frame, and the line of party members who may choose a command. */
#include "ct.h"

enum { NOBODY = 0x80, REDRAW_PANEL = 0xFE };

/* One turn of the battle menu: who opens, what is drawn, what the buttons do, where the hands are. */
static struct r_a16_c menu_turn(u16 a)
{
    struct r_a16_c left;

    BattleGfxOpenNextWindow(a);
    left = BattleGfxDrawMenu(a);
    left = BattleGfxMenuButtons(left.a, left.c);
    return BattleGfxMenuHands(left.a, left.c);
}

/*
 * @routine C1:106E BattleGfxFrame
 * WHAT IT DOES: Service 3: runs one round of the battle's display, two frames long: the fighters'
 * animation, their places, the menus.
 * HOW: If the help line was asked for something and the display is set up for it, the line is
 * emptied once and the message $75 is shown. Then a frame is waited for, the effect program does
 * its step, and one group of fighters is animated; the group's number goes back to what it was
 * before if that changed it. After the second frame the menu takes its turn if the vertical blank
 * has asked for one.
 * WAITS: for the vertical blank, twice.
 * Entry: the high byte of A; the carry is clear, from the doubling of the service's number.
 * Exit: the high byte of A and the carry of the last sum.
 */
struct r_a16_c BattleGfxFrame(u16 a)
{
    struct r_a16_c now = { a, false };
    u8 group;

    if (rd8(escape_not_looked_at) == 0) {
        u8 asked;

        wr8(enemy_walks_held, 0);
        asked = rd8(escape_held_frames);
        asked |= rd8(escape_held_frames + 1);
        if (asked != 0 && (rd8(battle_setup_flags) & 0x80)) {
            wr8(escape_held_frames, 0);
            wr8(escape_held_frames + 1, 0);
            if (rd8(escape_tried) == 0) {
                inc8(escape_tried);
                now = BattleGfxTechHelpEntry(W(HI(now.a), 0xFF), now.c);
                now = BattleGfxTechHelpEntry(W(HI(now.a), 0x75), now.c);
            }
        }
    }
    BattleGfxWaitFrame();
    now = BattleGfxScreenWorkEntry(now.a, now.c);
    wr8(group_before, rd8(figure_tile_turn));
    BattleGfxAnimate(now.a);
    group = rd8(group_before);
    if (group != rd8(figure_tile_turn)) {
        wr8(figure_tile_turn, group);
    }
    BattleGfxEnemiesWander();
    now = BattleGfxFindAllBoxes();
    wr8(figure_tiles_allowed, 0);
    BattleGfxWaitFrame();
    now = BattleGfxScreenWorkEntry(now.a, now.c);
    inc8(figure_tiles_allowed);
    if (rd8(quarter_frame_count) != 0) {
        wr8(quarter_frame_count, 0);
        menu_turn(now.a);
        wr8(battle_presses, 0);
    }
    BattleGfxEnemiesWander();
    return BattleGfxFindAllBoxes();
}

/*
 * @routine C1:10E3 BattleGfxMenuStep
 * WHAT IT DOES: Gives the battle menu its turn while an effect is running.
 * HOW: Only if the vertical blank has asked for one.
 * WAITS: no.
 * Entry: the high byte of A, and the carry. Exit: the same two as the menu leaves them, or as
 * they came.
 */
struct r_a16_c BattleGfxMenuStep(u16 a, bool c)
{
    if (rd8(quarter_frame_count) == 0) {
        return (struct r_a16_c){ a, c };
    }
    wr8(quarter_frame_count, 0);
    wr8(figure_tiles_allowed, 0);
    return menu_turn(a);
}

/*
 * @routine C1:10FA BattleGfxMenuAndEffectStep
 * WHAT IT DOES: Gives the battle menu its turn while an action is being played, and lets the
 * effect program do its step.
 * HOW: The menu only if the vertical blank has asked for it, the effect always.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the high byte of A.
 */
u16 BattleGfxMenuAndEffectStep(u16 a)
{
    struct r_a16_c now = { a, false };

    if (rd8(quarter_frame_count) != 0) {
        wr8(quarter_frame_count, 0);
        wr8(figure_tiles_allowed, 0);
        now = menu_turn(a);
    }
    return BattleGfxScreenWorkEntry(now.a, now.c).a;
}

/* Plays a sound of the menu. */
static void menu_sound(u8 which)
{
    wr8(sound_value_1, which);
    wr8(sound_command, 0x19);
    wr8(sound_value_2, 0x80);
    SoundDoorRequest();
}

/*
 * @routine C1:1B19 BattleGfxQueueMember
 * WHAT IT DOES: Service 1: a member's gauge is full, so he joins the line of those who may choose.
 * HOW: Nothing if his window is open already. His flag for a turn is set, he goes to the end of
 * the line, his hand goes to the command he chose last, and a sound is played.
 * WAITS: for the sound program.
 * Entry: the high byte of A; the member has a place of its own. Exit: nothing.
 */
void BattleGfxQueueMember(u16 a)
{
    u16 member = W(HI(a), rd8(menu_member_or_priority));
    u16 place;
    u8 who;

    if (!(rd8(command_window_members + member) & NOBODY)) {
        return;
    }
    set8(member_menu_entries + W(HI(a), rd8(member_order_starts + member)), 0x80);
    place = W(HI(a), rd8(members_in_line_count));
    who = rd8(menu_member_or_priority);
    wr8(members_in_line + place, who);
    member = W(HI(a), who);
    wr8(command_hands + member, rd8(recalled_command_cursors + member));
    inc8(members_in_line_count);
    menu_sound(0x42);
}

/*
 * @routine C1:1B55 BattleGfxHandSound
 * WHAT IT DOES: Plays the sound of the moving hand.
 * HOW: Sound 0 in the sound program's order.
 * WAITS: for the sound program.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxHandSound(void)
{
    menu_sound(0);
}

/*
 * @routine C1:1B67 BattleGfxOpenNextWindow
 * WHAT IT DOES: Opens the command window of the first member in line.
 * HOW: His tech window goes back to where it stood when he last chose. The line moves up; its
 * last place is filled from the one before it, not the other way round, so with three in line the
 * third stays where he is. The new window becomes the active one if there was none.
 * WAITS: no.
 * Entry: the high byte of A. Exit: nothing.
 */
void BattleGfxOpenNextWindow(u16 a)
{
    u8 who = rd8(members_in_line);
    u16 member;

    if (who & NOBODY) {
        return;
    }
    member = W(HI(a), who);
    wr8(order_partner_bits + member, 0);
    wr8(tech_window_hands + member, rd8(recalled_tech_rows + member));
    wr8(tech_list_tops + member, rd8(recalled_tech_scrolls + member));
    who = rd8(members_in_line);
    member = W(HI(a), who);
    wr8(command_window_members + member, who);
    wr8(drawn_window, REDRAW_PANEL);
    wr8(members_in_line, rd8(members_in_line + 1));
    wr8(members_in_line + 1, rd8(members_in_line + 2));
    wr8(members_in_line + 3, rd8(members_in_line + 2));
    dec8(members_in_line_count);
    inc8(open_window_count);
    if (rd8(active_window) & NOBODY) {
        wr8(active_window, LO(member));
    }
}

/*
 * @routine C1:1BAA BattleGfxRemoveMember
 * WHAT IT DOES: Service 2: a member can no longer choose (he has fallen, or cannot act), so his
 * window is closed, or he leaves the line.
 * HOW: In the line, those behind him move up. If his window is open but not the active one, only
 * the panel is asked for anew. If it is the active one, whatever was open in it is given up, the
 * menu goes back to the commands and the first open window becomes active, if there is one.
 * WAITS: no.
 * Entry: the member has a place of its own. Exit: 0, and the carry, always true.
 */
struct r_a16_c BattleGfxRemoveMember(void)
{
    u8 who = rd8(menu_member_or_priority);
    struct r_a16_c cleared;
    u8 window, level;
    u16 i;

    wr8(gfx_work_1, who);
    window = rd8(command_window_members + who);
    if (window & NOBODY) {
        who = rd8(gfx_work_1);
        for (i = 0; who != rd8(members_in_line + i); ) {
            i++;
            if (i == 3) {
                return (struct r_a16_c){ 0, true };
            }
        }
        do {
            wr8(members_in_line + i, rd8(members_in_line + 1 + i));
            i++;
        } while (i < 3);
        dec8(members_in_line_count);
        return (struct r_a16_c){ 0, true };
    }

    dec8(open_window_count);
    if (window != rd8(active_menu_member)) {
        wr8(command_window_members + rd8(menu_member_or_priority), 0xFF);
        wr8(drawn_window, REDRAW_PANEL);
    } else {
        level = rd8(menu_to_return_to);
        if (level != 0) {
            wr8(open_window_kind, (u8)(level - 1));
            wr8(menu_to_return_to, 0);
            wr8(panel_held, 0);
        }
        wr8(picking_target, 0);
        wr8(target_pick_unused, 0);
        wr8(target_hand, 0);
        wr8(open_window_kind, 0);
        wr8(battle_waits, 0);
        wr8(drawn_window, REDRAW_PANEL);
        wr8(command_window_members + rd8(menu_member_or_priority), 0xFF);
        for (i = 0; ; ) {
            window = rd8(command_window_members + i);
            wr8(active_window, window);
            wr8(active_menu_member, window);
            if (!(window & NOBODY)) {
                break;
            }
            i++;
            if (i == 3) {
                wr8(active_window, 0xFF);
                wr8(active_menu_member, 0xFF);
                break;
            }
        }
    }
    cleared = BattleGfxClearWindowLayer();
    wr8(tech_list_being_made, 0);
    return cleared;
}
