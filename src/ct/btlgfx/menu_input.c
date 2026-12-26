/* What the buttons do in the battle menu: choosing a command, a tech, an item and a target. */
#include "ct.h"

enum {
    LEVEL_COMMANDS = 0, LEVEL_TECHS = 1, LEVEL_ITEMS = 2,
    NOBODY = 0x80, REDRAW_PANEL = 0xFE,
    /* the first byte of the buttons */
    CONFIRM = 0x80, OTHER = 0x40, PAGE_DOWN = 0x20, PAGE_UP = 0x10, CANCEL = 0x08,
    /* the second byte */
    UP = 0x08, DOWN = 0x04, LEFT = 0x02, RIGHT = 0x01,
    VISIBLE = VER(3, 6),        /* techs or items in view */
    LAST_SCROLL = 0xFA
};

/* The high byte of A and the carry, as they go through the menu. */
typedef struct r_a16_c State;

/* The buttons have been used. */
static State done(State now)
{
    BattleGfxClearButtons();
    return now;
}

static u16 active_member(State now)
{
    return W(HI(now.a), rd8(active_menu_member));
}

/* Frame of the item window in place of the panel's. */
static void show_item_frame(void)
{
    u16 i;

    for (i = 0; i != 0x180; i++) {
        wr8(lower_window_map + i, rd8(item_window_frame + i));
    }
}

/* Looks for the targets of what was picked, and goes on to choosing if there are any. */
static State look_for_targets(State now)
{
    now = BattleGfxFindTargets(now.a);
    if (rd8(no_target_mark) & 0x80) {
        wr8(target_hand, 0);
    } else {
        inc8(target_changed);
        inc8(picking_target);
    }
    return done(now);
}

/* ---- the commands ---- */

/* The active window has moved to that of `member`: his hand goes to the same command. */
static State window_moved(State now, u8 window)
{
    u16 other = W(HI(now.a), window);
    u16 member = active_member(now);

    if (rd8(keep_command_cursor) == 0) {
        wr8(command_hands + other, rd8(command_hands + member));
    } else {
        wr8(command_hands + member, rd8(recalled_command_cursors + member));
    }
    return done(now);
}

static void sound_if_several_windows(void)
{
    if (rd8(open_window_count) != 1) {
        BattleGfxHandSound();
    }
}

static State window_to_the_left(State now)
{
    u8 window;

    sound_if_several_windows();
    do {
        dec8(active_window);
        window = rd8(active_window);
        if (window & 0x80) {
            window = 2;
            wr8(active_window, window);
        }
        window = rd8(command_window_members + W(HI(now.a), window));
    } while (window & NOBODY);
    return window_moved(now, window);
}

static State window_to_the_right(State now)
{
    u8 window;

    sound_if_several_windows();
    do {
        inc8(active_window);
        window = rd8(active_window);
        now.c = window >= 3;
        if (window == 3) {
            wr8(active_window, 0);
            window = 0;
            now.a = 0;
        }
        window = rd8(command_window_members + W(HI(now.a), window));
    } while (window & NOBODY);
    return window_moved(now, window);
}

static State command_up(State now)
{
    u16 member = active_member(now);

    if (dec8(command_hands + member) & 0x80) {
        wr8(command_hands + member, 2);
    }
    inc8(command_hand_redraw);
    return done(now);
}

static State command_down(State now)
{
    u16 member = active_member(now);
    u8 command;

    inc8(command_hands + member);
    command = rd8(command_hands + member);
    now.c = command >= 3;
    if (command == 3) {
        wr8(command_hands + member, 0);
    }
    inc8(command_hand_redraw);
    return done(now);
}

static State open_techs(State now)
{
    if (rd8(no_escape) & 1) {
        return done(now);
    }
    wr8(partner_target_mark, 0xFF);
    wr8(panel_held, 0);
    wr8(techs_checked, 0);
    inc8(tech_list_being_made);
    now.a = BattleGfxBuildTechList(now.a);
#if JP
    {
        u8 part;

        inc8(tech_list_part);
        part = rd8(tech_list_part);
        now.c = part >= 3;
        if (part != 3) {
            return done(now);
        }
    }
#else
    now = BattleGfxMarkTechLines();
#endif
    wr8(tech_list_being_made, 0);
    wr8(order_kind, 1);
    wr8(open_window_kind, LEVEL_TECHS);
    wr8(tech_frame_step, 0);
    inc8(tech_frame_wanted);
    return done(now);
}

static State open_items(State now)
{
    if (rd8(no_escape) != 0) {
        return done(now);
    }
    wr8(panel_held, 0);
    wr8(order_kind, 2);
    wr8(gfx_work_1, rd8(item_list_top));
    BattleGfxDrawItemList(now.a);
    BattleGfxAskCommandMap();
    show_item_frame();
    inc8(panel_map_changed);
    wr8(open_window_kind, LEVEL_ITEMS);
    return done((State){ 0, true });
}

/* The command the hand is at has been picked. */
static State pick_command(State now)
{
    enum { ATTACK = 0, TECH = 1, ONE_ENEMY = 7 };
    u8 command;

    wr8(framed_target, 0xFF);
    now = BattleGfxFindFighter(active_member(now));
    command = rd8(command_hands + active_member(now));
    if (command == ATTACK) {
        now = BattleGfxHelp11Entry(W(HI(now.a), 0xFF), now.c);
        inc8(command_hand_redraw);
        inc8(command_hand_redraw);
        wr8(target_kind, ONE_ENEMY);
        wr8(order_kind, 0);
        now = BattleGfxFindTargets(now.a);
        inc8(target_changed);
        inc8(picking_target);
        return done(now);
    }
    if (command == TECH) {
        return open_techs(now);
    }
    return open_items(now);
}

static State command_buttons(State now)
{
    wr8(panel_held, 0);
    wr8(battle_waits, 0);
    if (rd8(tech_list_being_made) != 0) {
        return pick_command(now);           /* the tech list is still being built */
    }
#if JP
    wr8(tech_list_part, 0);
#endif
    if (rd8(keep_command_cursor) != 0) {
        u16 member = active_member(now);

        if (rd8(battle_presses) & OTHER) {
            inc8(quick_attack);
            wr8(command_hands + member, 0);
            now.a = 0;
            return pick_command(now);
        }
    }
    if (rd8(battle_presses + 1) & LEFT) {
        return window_to_the_left(now);
    }
    if (rd8(battle_presses + 1) & UP) {
        BattleGfxHandSound();
        return command_up(now);
    }
    if (rd8(battle_presses + 1) & DOWN) {
        BattleGfxHandSound();
        return command_down(now);
    }
    if (rd8(battle_presses + 1) & RIGHT) {
        return window_to_the_right(now);
    }
    if (rd8(battle_presses) & CONFIRM) {
        BattleGfxHandSound();
        return pick_command(now);
    }
    return done(now);
}

/* ---- the techs ---- */

static State pick_tech(State now)
{
    if (rd8(techs_checked) == 0) {
        return done(now);
    }
    if (rd8(tech_at_hand + 2) & 0x80) {
        return done(now);
    }
    wr8(target_kind, rd8(tech_at_hand + 1));
    return look_for_targets(now);
}

static State leave_techs(void)
{
    State now = BattleGfxClearWindowLayer();
    u16 member;

    wr8(open_window_kind, LEVEL_COMMANDS);
    wr8(drawn_window, 0xFF);
    member = active_member(now);
    wr8(tech_window_hands + member, rd8(recalled_tech_rows + member));
    wr8(tech_list_tops + member, rd8(recalled_tech_scrolls + member));
    return done(now);
}

/* The hand goes back in the list, `step` techs at a time, past what it cannot stop at. If it leaves
   the window at the top, the list scrolls by lines of `line` techs until it is back in view. */
static State tech_back(State now, u8 step, u8 line, bool same_column)
{
    u16 member;
    u8 at;

    wr8(gfx_work_2, 0);
    member = active_member(now);
    do {
        inc8(gfx_work_2);
        at = rd8(gfx_work_1);
        now.c = at >= step;
        if (!now.c) {
            return done(now);
        }
        at = (u8)(at - step);
        wr8(gfx_work_1, at);
    } while (rd8(tech_line_marks + W(HI(now.a), at)) == 0);

    wr8(gfx_work_2 + 1, rd8(tech_window_hands + member));
    do {
        at = rd8(gfx_work_2 + 1);
        now.c = at >= step;
        wr8(gfx_work_2 + 1, (u8)(at - step));
    } while (dec8(gfx_work_2) != 0);
    at = rd8(gfx_work_2 + 1);
    if (!(at & 0x80)) {
        wr8(tech_window_hands + member, at);
        return done(now);
    }
    if (rd8(tech_list_tops + member) == 0) {
        return done(now);
    }
    wr8(tech_window_hands + member, rd8(gfx_work_2 + 1));
    do {
        dec8(tech_list_tops + member);
        now.c = false;
        at = add8(rd8(tech_window_hands + member), line, &now.c);
        wr8(tech_window_hands + member, at);
    } while (at & 0x80);
    if (same_column) {
        wr8(tech_window_hands + member, rd8(gfx_work_2 + 1) & 1);
    }
    return done(now);
}

/* The hand goes on in the list; the same the other way round. */
static State tech_on(State now, u8 step, u8 line)
{
    u16 member;
    u8 at;

    wr8(gfx_work_2, 0);
    member = active_member(now);
    do {
        inc8(gfx_work_2);
        at = (u8)(rd8(gfx_work_1) + step);
        now.c = at >= rd8(tech_list_lengths + member);
        if (now.c) {
            return done(now);
        }
        wr8(gfx_work_1, at);
    } while (rd8(tech_line_marks + W(HI(now.a), at)) == 0);

    wr8(gfx_work_2 + 1, rd8(tech_window_hands + member));
    do {
        wr8(gfx_work_2 + 1, (u8)(rd8(gfx_work_2 + 1) + step));
    } while (dec8(gfx_work_2) != 0);
    at = rd8(gfx_work_2 + 1);
    if (at < VISIBLE) {
        wr8(tech_window_hands + member, at);
    } else {
        wr8(tech_window_hands + member, rd8(gfx_work_2 + 1));
        do {
            inc8(tech_list_tops + member);
            at = (u8)(rd8(tech_window_hands + member) - line);
            wr8(tech_window_hands + member, at);
        } while (at >= VISIBLE);
    }
    now.c = false;
    return done(now);
}

static State tech_buttons(State now)
{
    u16 member = active_member(now);
    u8 line = rd8(tech_list_tops + member);
#if !JP
    u8 pad;
#endif

#if JP
    line = (u8)(line << 1);
#endif
    now.c = false;
    line = add8(line, rd8(tech_window_hands + member), &now.c);
    wr16(gfx_work_1, W(HI(now.a), line));

    if (rd8(battle_presses) & CONFIRM) {
        BattleGfxHandSound();
        return pick_tech(now);
    }
    if (rd8(battle_presses) & CANCEL) {
        BattleGfxHandSound();
        return leave_techs();
    }
#if JP
    if (rd8(battle_presses + 1) & UP) {
        BattleGfxHandSound();
        return tech_back(now, 2, 2, false);
    }
    if (rd8(battle_presses + 1) & DOWN) {
        BattleGfxHandSound();
        return tech_on(now, 2, 2);
    }
    if (rd8(battle_presses + 1) & LEFT) {
        BattleGfxHandSound();
        return tech_back(now, 1, 2, true);
    }
    if (rd8(battle_presses + 1) & RIGHT) {
        BattleGfxHandSound();
        return tech_on(now, 1, 2);
    }
#else
    pad = rd8(battle_presses + 1);
    if (pad & (UP | LEFT)) {
        BattleGfxHandSound();
        return tech_back(now, 1, 1, false);
    }
    pad = rd8(battle_presses + 1);
    if (pad & (DOWN | RIGHT)) {
        BattleGfxHandSound();
        return tech_on(now, 1, 1);
    }
#endif
    return done(now);
}

/* ---- the items ---- */

static State pick_item(State now)
{
    enum { ITEM_SIZE = 5, NOT_IN_BATTLE = 0x80 };
    u8 item = rd8(item_list_top);
    u16 record;

    now.c = false;
    item = add8(item, rd8(item_hand_row), &now.c);
    wr8(gfx_work_1, item);
    wr8(byte_factor_1, item);
    wr8(byte_factor_2, ITEM_SIZE);
    now.a = BattleGfxMultiply();
    record = rd16(byte_product);
    if (rd8(held_items + 2 + record) & NOT_IN_BATTLE) {
        return done(now);
    }
    if (rd8(held_items + 3 + record) == 0) {
        return done(now);
    }
    wr8(item_picked, rd8(held_items + record));
    wr8(target_kind, rd8(held_items + 1 + record));
    wr16(item_picked_place, record);
    return look_for_targets(now);
}

static State leave_items(void)
{
    State now = BattleGfxClearWindowLayer();

    wr8(open_window_kind, LEVEL_COMMANDS);
    wr8(drawn_window, 0xFF);
    wr8(drawn_item_row, 0xFF);
    return done(now);
}

/* A line up; at the top line the list moves instead. */
static State item_up(State now)
{
    enum { STEP = VER(1, 2) };
    u8 line = rd8(item_hand_row);

#if JP
    now.c = line >= STEP;
    if (!now.c) {
        now = BattleGfxItemListUp(now.a, now.c);
    }
#else
    if (line == 0) {
        now = BattleGfxItemListUp(now.a, now.c);
    }
#endif
    line = rd8(item_hand_row);
    now.c = line >= STEP;
    if (now.c) {
        wr8(item_hand_row, (u8)(line - STEP));
    }
    return done(now);
}

/* A line down; at the bottom line the list moves instead. */
static State item_down(State now)
{
    enum { STEP = VER(1, 2) };
    u8 line = rd8(item_hand_row);

    if (VER(line == VISIBLE - STEP, line >= VISIBLE - STEP)) {
        now = BattleGfxItemListDown(now.a);
    }
    line = (u8)(rd8(item_hand_row) + STEP);
    now.c = line >= VISIBLE;
    if (!now.c) {
        wr8(item_hand_row, line);
    }
    return done(now);
}

#if JP
/* One item back, over the line's end if need be. */
static State item_left(State now)
{
    if (rd8(item_hand_row) != 0) {
        dec8(item_hand_row);
        return done(now);
    }
    if (rd8(item_list_top) != 0) {
        inc8(item_hand_row);
    }
    return done(BattleGfxItemListUp(now.a, now.c));
}

/* One item on. */
static State item_right(State now)
{
    u8 place = rd8(item_hand_row);

    now.c = place >= VISIBLE - 1;
    if (place != VISIBLE - 1) {
        inc8(item_hand_row);
        return done(now);
    }
    place = rd8(item_list_top);
    now.c = place >= LAST_SCROLL;
    if (place == LAST_SCROLL) {
        return done(now);
    }
    dec8(item_hand_row);
    return done(BattleGfxItemListDown(now.a));
}
#endif

static State items_page_down(State now)
{
    u8 top = (u8)(rd8(item_list_top) + VISIBLE);

    if (top >= LAST_SCROLL || top == 0) {
        top = LAST_SCROLL;
    }
    wr8(item_list_top, top);
    wr8(gfx_work_1, top);
    return done(BattleGfxItemListRedrawDown(now.a));
}

static State items_page_up(State now)
{
    u8 top = rd8(item_list_top);

    if (top >= VISIBLE) {
        top = (u8)(top - VISIBLE);
    } else {
        top = 0;
        now.a = 0;
    }
    wr8(item_list_top, top);
    wr8(gfx_work_1, top);
    return done(BattleGfxItemListRedrawUp(now.a));
}

static State item_buttons(State now)
{
#if !JP
    u8 pad;
#endif

    if (rd8(battle_presses) & CONFIRM) {
        BattleGfxHandSound();
        return pick_item(now);
    }
    if (rd8(battle_presses) & CANCEL) {
        BattleGfxHandSound();
        return leave_items();
    }
#if JP
    if (rd8(battle_presses + 1) & UP) {
        BattleGfxHandSound();
        return item_up(now);
    }
    if (rd8(battle_presses + 1) & DOWN) {
        BattleGfxHandSound();
        return item_down(now);
    }
    if (rd8(battle_presses + 1) & LEFT) {
        BattleGfxHandSound();
        return item_left(now);
    }
    if (rd8(battle_presses + 1) & RIGHT) {
        BattleGfxHandSound();
        return item_right(now);
    }
#else
    pad = rd8(battle_presses + 1);
    if (pad & (UP | LEFT)) {
        BattleGfxHandSound();
        return item_up(now);
    }
    pad = rd8(battle_presses + 1);
    if (pad & (DOWN | RIGHT)) {
        BattleGfxHandSound();
        return item_down(now);
    }
#endif
    if (rd8(battle_presses) & PAGE_DOWN) {
        BattleGfxHandSound();
        return items_page_down(now);
    }
    if (rd8(battle_presses) & PAGE_UP) {
        BattleGfxHandSound();
        return items_page_up(now);
    }
    if (rd8(item_window_redraw) != 0) {
        wr8(gfx_work_1, rd8(item_list_top));
        now = BattleGfxDrawItemList(now.a);
        wr8(drawn_item_hand, 0xFF);
        wr8(drawn_item_row, 0xFF);
        wr8(item_window_redraw, 0);
    }
    return done(now);
}

/* ---- the target ---- */

/* Choosing a target is given up: back to where it was picked. */
static State leave_targets(State now)
{
    u8 level;

    wr8(target_hand, 0);
    wr8(target_pick_unused, 0);
    dec8(picking_target);
    level = rd8(menu_to_return_to);
    if (level != 0) {
        wr8(open_window_kind, (u8)(level - 1));
        wr8(panel_held, 0);
        wr8(menu_to_return_to, 0);
        if (rd8(open_window_kind) == LEVEL_TECHS) {
            wr8(tech_frame_step, 0);
            inc8(tech_frame_wanted);
        } else {
            show_item_frame();
            now = (State){ 0, true };
            wr8(drawn_item_row, 0xFF);
            inc8(panel_map_changed);
        }
    }
    BattleGfxHideTargetHands();
    return now;
}

static State target_buttons(State now)
{
    now = BattleGfxFindTargets(now.a);
    if (rd8(no_target_mark) & 0x80) {
        wr8(target_hand, 0);
        return leave_targets(now);
    }
    if (!(rd8(battle_presses) & CANCEL)) {
        return BattleGfxTargetButtons(now.a, now.c);
    }
    BattleGfxHandSound();
    return leave_targets(now);
}

/*
 * @routine C1:1153 BattleGfxMenuButtons
 * WHAT IT DOES: Does what the pressed buttons ask for in the battle menu.
 * HOW: Items won meanwhile are put into the list first. Without an active window nothing more
 * happens. While a target is being picked the buttons go there; otherwise the marker over the
 * active member is drawn, and the level decides. Commands: left and right change the window, up
 * and down the command, the first button picks it; while a certain option is on, another button
 * attacks at once. Techs: the hand skips headings, and the list scrolls when it leaves the window.
 * The Japanese version has two techs or items in a line, so left and right work by themselves
 * there. Items: also a page up or down. The buttons are cleared when they have been used.
 * WAITS: for the sound program, when a sound is played.
 * Entry: the high byte of A, and the carry. Exit: the same two as the last thing done leaves them.
 */
struct r_a16_c BattleGfxMenuButtons(u16 a, bool c)
{
    State now = BattleGfxHandItemBack(a, c);
    u8 level;

    if (rd8(active_menu_member) & NOBODY) {
        return done(now);
    }
    if (rd8(picking_target) != 0) {
        return target_buttons(now);
    }
    now = BattleGfxMarkActiveMember();
    level = rd8(open_window_kind);
    if (level == LEVEL_COMMANDS) {
        return command_buttons(now);
    }
    wr8(battle_waits, rd8(battle_mode_setting));
    if (level == LEVEL_TECHS) {
        return tech_buttons(now);
    }
    return item_buttons(now);
}

/*
 * @routine C1:15B6 BattleGfxItemFrameLeft
 * WHAT IT DOES: Begins to put the item window's frame up. No code is known to come here.
 * HOW: A piece left over from an earlier way of leaving the target. It copies the first cell only:
 * where it should go on copying it branches into the target's buttons, which now stand there. The
 * way that asks for the transfer and hides the hands cannot be reached.
 * WAITS: as the target's buttons do.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxItemFrameLeft(void)
{
    u16 i = 0;

    wr8(lower_window_map, rd8(item_window_frame));
    i++;
    if (i != 0x180) {
        BattleGfxTargetButtons(0, false);
        return;
    }
    inc8(panel_map_changed);
    BattleGfxHideTargetHands();
}

/*
 * @routine C1:15C8 BattleGfxHideTargetHands
 * WHAT IT DOES: Takes the four hands that point at targets off the screen.
 * HOW: Their high position bits are set and they are moved below the picture. If the menu is at
 * the commands, the hand there is asked for again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxHideTargetHands(void)
{
    u16 sprite;

    if (rd8(open_window_kind) == LEVEL_COMMANDS) {
        inc8(command_hand_redraw);
    }
    set8(sprite_high_table, 0x55);
    for (sprite = 0; sprite != 16; sprite += 4) {
        wr8(sprite_table + 1 + sprite, 0xF0);
    }
    BattleGfxTargetButtonsDone();
}

/*
 * @routine C1:15E8 BattleGfxTargetButtons
 * WHAT IT DOES: Does what the pressed buttons ask for while a target is being picked.
 * HOW: Either of two buttons takes the target. If the target is a fixed group nothing else counts;
 * otherwise right and down go on to the next one, left and up to the one before.
 * WAITS: for the sound program, when a sound is played.
 * Entry: the high byte of A, and the carry. Exit: the same two as the last thing done leaves them.
 */
struct r_a16_c BattleGfxTargetButtons(u16 a, bool c)
{
    if (rd8(battle_presses) & (CONFIRM | OTHER)) {
        BattleGfxHandSound();
        return BattleGfxGiveOrder(a, c);
    }
    if (!(rd8(whole_group_mark) & 0x80)) {
        if (rd8(battle_presses + 1) & (DOWN | RIGHT)) {
            inc8(target_changed);
            BattleGfxHandSound();
            return BattleGfxNextTarget(a);
        }
        if (rd8(battle_presses + 1) & (UP | LEFT)) {
            inc8(target_changed);
            BattleGfxHandSound();
            BattleGfxPreviousTarget(a);
            return (State){ a, c };
        }
    }
    BattleGfxTargetButtonsDone();
    return (State){ a, c };
}

/*
 * @routine C1:1617 BattleGfxTargetButtonsDone
 * WHAT IT DOES: Ends the look at the buttons while a target is being picked.
 * HOW: Jumps to the routine that clears them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTargetButtonsDone(void)
{
    BattleGfxClearButtons();
}

/*
 * @routine C1:161A BattleGfxGiveOrder
 * WHAT IT DOES: The target is taken: writes the member's order down for the battle's logic, and
 * closes his window.
 * HOW: Kind $80 is an attack, $20 a tech, $40 an item. With a tech those who help lose their turn
 * too; its place in the list is kept if the option for remembering is on. An item is counted down
 * at once. The command is remembered for the next time unless the quick button was used, and all
 * members' hands go back to the attack if that option is off. The order is a record of its own for
 * each member: flags, kind, command, target, who helps, and the tech or item. Then the first open
 * window becomes the active one.
 * WAITS: no.
 * Entry: the high byte of A, and the carry. Exit: the high byte of A, 0; and the carry as the last
 * compare leaves it.
 */
struct r_a16_c BattleGfxGiveOrder(u16 a, bool c)
{
    enum { KIND_ATTACK = 0x80, KIND_TECH = 0x20, KIND_ITEM = 0x40, NO_HELPER = 0xF0 };
    State now = { a, c };
    u16 member, i;
    u8 level = rd8(menu_to_return_to);
    u8 who, window;

    if (level != 0) {
        wr8(open_window_kind, (u8)(level - 1));
        wr8(menu_to_return_to, 0);
    }
    dec8(picking_target);
    level = rd8(open_window_kind);
    if (level == LEVEL_COMMANDS) {
        wr8(gfx_work_1, KIND_ATTACK);
        wr8(gfx_work_2, 0xFF);
    } else if (level == LEVEL_TECHS) {
        u8 helpers;

        if (rd8(keep_list_cursors) != 0) {
            member = active_member(now);
            wr8(recalled_tech_scrolls + member, rd8(tech_list_tops + member));
            wr8(recalled_tech_rows + member, rd8(tech_window_hands + member));
            wr8(recalled_techs + member, rd8(tech_at_hand));
        }
        helpers = rd8(partner_target_mark);
        now.c = helpers == 0xFF;
        if (helpers != 0xFF) {
            wr8(gfx_work_1, helpers & 0x0F);
            BattleGfxTakeHelper(now.a);
            helpers = rd8(partner_target_mark) & 0xF0;
            now.c = helpers == NO_HELPER;
            if (helpers != NO_HELPER) {
                struct r_a8_c second = BattleGfxOver16(helpers);

                now.c = second.c;
                wr8(gfx_work_1, second.a);
                BattleGfxTakeHelper(now.a);
            }
        }
        wr8(gfx_work_2, rd8(partner_target_mark));
        wr8(gfx_work_3, rd8(tech_at_hand));
        wr8(gfx_work_1, KIND_TECH);
    } else {
        dec8(held_items + 3 + rd16(item_picked_place));
        wr8(drawn_item_row, 0xFF);
        wr8(gfx_work_1, KIND_ITEM);
        wr8(gfx_work_3, rd8(item_picked));
        wr8(gfx_work_2, 0xFF);
        if (rd8(keep_list_cursors) == 0) {
            wr8(item_hand_row, 0);
            wr8(item_list_top, 0);
        }
    }

    if (rd8(quick_attack) == 0) {
        member = active_member(now);
        wr8(recalled_command_cursors + member, rd8(command_hands + member));
        if (rd8(keep_command_cursor) == 0) {
            for (i = 0; i != 3; i++) {
                wr8(command_hands + i, 0);
            }
            for (i = 0; i != 3; i++) {
                wr8(recalled_command_cursors + i, 0);
            }
        }
    }
    wr8(quick_attack, 0);
    wr8(target_pick_unused, 0);
    wr8(target_hand, 0);
    wr8(panel_held, 0);

    i = W(HI(a), rd8(command_queue_length));
    who = rd8(active_menu_member);
    member = W(HI(a), who);
    wr8(command_queue + i, who);
    i = W(HI(a), rd8(member_order_starts + member));
    wr8(member_menu_entries + i, (rd8(member_menu_entries + i) & 0x7F) | 0x40);
    who = rd8(gfx_work_1);
    who |= rd8(order_partner_bits + member);
    wr8(member_menu_entries + 1 + i, who);
    wr8(member_menu_entries + 2 + i, rd8(order_kind));
    wr8(member_menu_entries + 3 + i, rd8(targets_shown));
    wr8(member_menu_entries + 5 + i, rd8(gfx_work_2));
    wr8(member_menu_entries + 6 + i, rd8(gfx_work_3));
    inc8(command_queue_length);
    wr8(open_window_kind, LEVEL_COMMANDS);
    wr8(drawn_window, REDRAW_PANEL);
    dec8(open_window_count);
    wr8(command_window_members + active_member(now), 0xFF);

    now.a = 0;
    for (i = 0; ; ) {
        window = rd8(command_window_members + i);
        wr8(active_window, window);
        wr8(active_menu_member, window);
        if (!(window & NOBODY)) {
            break;
        }
        i++;
        now.c = i == 3;
        if (i == 3) {
            wr8(active_window, 0xFF);
            wr8(active_menu_member, 0xFF);
            break;
        }
    }
    wr8(tech_list_being_made, 0);
    wr8(battle_waits, 0);
    return done(now);
}

/*
 * @routine C1:174E BattleGfxTakeHelper
 * WHAT IT DOES: Takes a member who helps with a combined tech out of the menu: he has no order of
 * his own this time.
 * HOW: His window is closed, with the count of open ones going down if it was open, and his flag
 * for a turn is taken away.
 * WAITS: no.
 * Entry: the high byte of A; the member has a place of its own. Exit: nothing.
 */
void BattleGfxTakeHelper(u16 a)
{
    u16 member = W(HI(a), rd8(gfx_work_1));

    if (!(rd8(command_window_members + member) & NOBODY)) {
        dec8(open_window_count);
    }
    wr8(command_window_members + member, 0xFF);
    clear8(member_menu_entries + W(HI(a), rd8(member_order_starts + member)), 0x80);
}

/*
 * @routine C1:176C BattleGfxNextTarget
 * WHAT IT DOES: Points at the next target that can be chosen.
 * HOW: Goes on through the list of eleven, from the last to the first, past empty places. It
 * would never end with an empty list.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the high byte of A, and the carry of the last compare.
 */
struct r_a16_c BattleGfxNextTarget(u16 a)
{
    State now = { a, false };
    u8 place, target;

    do {
        inc8(target_hand);
        place = rd8(target_hand);
        now.c = place >= 11;
        if (place == 11) {
            place = 0;
            now.a = 0;
            wr8(target_hand, place);
        }
        target = rd8(area_fighters_found + W(HI(now.a), place));
    } while (target & 0x80);
    wr8(targets_shown, target);
    return done(now);
}

/*
 * @routine C1:1786 BattleGfxPreviousTarget
 * WHAT IT DOES: Points at the target before this one that can be chosen.
 * HOW: Goes back through the list of eleven, from the first to the last, past empty places. It
 * would never end with an empty list.
 * WAITS: no.
 * Entry: the high byte of A. Exit: nothing.
 */
void BattleGfxPreviousTarget(u16 a)
{
    u8 place, target;

    do {
        dec8(target_hand);
        place = rd8(target_hand);
        if (place & 0x80) {
            place = 10;
            wr8(target_hand, place);
        }
        target = rd8(area_fighters_found + W(HI(a), place));
    } while (target & 0x80);
    wr8(targets_shown, target);
    BattleGfxClearButtons();
}

/*
 * @routine C1:179C BattleGfxClearButtons
 * WHAT IT DOES: Forgets the pressed buttons, so that each press counts once.
 * HOW: Clears both bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearButtons(void)
{
    wr8(battle_presses, 0);
    wr8(battle_presses + 1, 0);
}
