/* The pointing hands of the battle menu: the marker over the active member, the hands at helpers and
   targets, and the hand and arrows of the item window. They are the first four sprites. */
#include "ct.h"

enum {
    OFF_SCREEN = 0xF0, FAR_BITS = 0x55, HAND_LOOK = 0x32,
    WHITE = 0x29, WHITE_FLIPPED = 0xA9, BLANK = 0xFF, ARROW = 0x7F,
    NOBODY = 0x80, SPRITE = 4
};

/* Puts a hand beside a fighter, 16 dots to the left. Gives the carry of the last sum. */
static bool point_at(u16 fighter, u16 sprite)
{
    bool carry = false;
    u8 at = rd8(fighter_x + fighter);

    at = (u8)(at + rd8(fighter_body_dx + fighter));
    wr8(sprite_table + sprite, (u8)(at - 0x10));
    at = rd8(fighter_y + fighter);
    at = add8(at, rd8(fighter_body_dy + fighter), &carry);
    wr8(sprite_table + 1 + sprite, at);
    return carry;
}

static void hide_hands(void)
{
    u16 sprite;

    set8(sprite_high_table, FAR_BITS);
    for (sprite = 0; sprite != 4 * SPRITE; sprite += SPRITE) {
        wr8(sprite_table + 1 + sprite, OFF_SCREEN);
    }
}

/* The look and the first character for the first `count` hands. */
static void dress_hands(u16 count)
{
    u16 i;

    for (i = 0; i != count; i++) {
        wr8(sprite_table + 3 + i * SPRITE, HAND_LOOK);
    }
    for (i = 0; i != count; i++) {
        wr8(sprite_table + 2 + i * SPRITE, 0);
    }
}

/*
 * @routine C1:1115 BattleGfxMarkActiveMember
 * WHAT IT DOES: Draws the marker over the member whose window is active.
 * HOW: Four sprites from a table, moved to where he stands; the colours in use now go into their
 * look.
 * WAITS: no.
 * Entry: nothing. Exit: 0, and the carry, always true.
 */
struct r_a16_c BattleGfxMarkActiveMember(void)
{
    u16 member = rd8(active_menu_member);
    u16 i;

    for (i = 0; i != 4 * SPRITE; i += SPRITE) {
        u8 part = rd8(member_marker_sprites + i);

        wr8(sprite_table + i, (u8)(part + rd8(fighter_x + member)));
        part = rd8(member_marker_sprites + 1 + i);
        wr8(sprite_table + 1 + i, (u8)(part + rd8(fighter_y + member)));
        wr8(sprite_table + 2 + i, rd8(member_marker_sprites + 2 + i));
        part = rd8(member_marker_sprites + 3 + i) & 0xF1;
        part |= rd8(cursor_sprite_marks);
        wr8(sprite_table + 3 + i, part);
    }
    wr8(sprite_high_table, 0xAA);
    return (struct r_a16_c){ 0, true };
}

/* With a combined tech at the hand, hands point at all who take part; with another the marker
   stands over the active member. */
static struct r_a16_c tech_hands(struct r_a16_c now)
{
    enum { FIRST_COMBINED = 0x39, NO_SECOND = 0xF0 };
    u8 helpers = rd8(tech_at_hand);

    if (helpers < FIRST_COMBINED || rd8(partner_target_mark) == 0xFF) {
        return BattleGfxMarkActiveMember();
    }
    hide_hands();
    dress_hands(3);
    point_at(W(HI(now.a), rd8(active_menu_member)), 0);
    helpers = rd8(partner_target_mark) & 0x0F;
    point_at(W(HI(now.a), helpers), SPRITE);
    wr8(sprite_high_table, rd8(sprite_high_table) & 0xFA);
    helpers = rd8(partner_target_mark) & 0xF0;
    now.c = true;
    if (helpers != NO_SECOND) {
        helpers = BattleGfxOver16(helpers).a;
        now.c = point_at(W(HI(now.a), helpers), 2 * SPRITE);
        wr8(sprite_high_table, rd8(sprite_high_table) & 0xEF);
    }
    return now;
}

/* The item window: arrows that say the list goes on above and below, and the hand at the line. */
static struct r_a16_c item_hand(struct r_a16_c now)
{
    enum { LAST_SCROLL = 0xFA };
    u8 top, line;
    u16 at, i;
    bool same;

    wr8(gfx_work_1, 0);
    top = rd8(item_list_top);
    if (top != rd8(drawn_item_row)) {
        top = rd8(item_list_top);
        if (top == 0) {
            wr8(command_window_map + 572, BLANK);
            wr8(command_window_map + 828, ARROW);
            wr8(command_window_map + 573, WHITE_FLIPPED);
            wr8(command_window_map + 829, WHITE_FLIPPED);
        } else if (rd8(item_list_top) != LAST_SCROLL) {
            wr8(command_window_map + 572, ARROW);
            wr8(command_window_map + 828, ARROW);
            wr8(command_window_map + 573, WHITE);
            wr8(command_window_map + 829, WHITE_FLIPPED);
        } else {
            wr8(command_window_map + 572, ARROW);
            wr8(command_window_map + 828, BLANK);
            wr8(command_window_map + 573, WHITE);
            wr8(command_window_map + 829, WHITE);
        }
        inc8(gfx_work_1);
    }

    line = rd8(item_hand_row);
    same = line == rd8(drawn_item_hand);
    if (same) {
        top = rd8(item_list_top);
        same = top == rd8(drawn_item_row);
        if (!same) {
            wr8(drawn_item_row, top);
        }
    }
    now.c = true;
    if (!same) {
        line = rd8(drawn_item_hand);
        if (line & 0x80) {
            line = 0;
            now.a = 0;
        }
        at = rd16(item_hand_cells + W(HI(now.a), line << 1));
        now.a = 0;
        wr8(command_window_map + 448 + at, BLANK);
        wr8(command_window_map + 450 + at, BLANK);
        wr8(command_window_map + 512 + at, BLANK);
        wr8(command_window_map + 514 + at, BLANK);
        line = rd8(item_hand_row);
        wr8(drawn_item_hand, line);
        now.c = (line & 0x80) != 0;
        at = rd16(item_hand_cells + (u8)(line << 1));
        wr8(command_window_map + 448 + at, 0x60);
        wr8(command_window_map + 450 + at, 0x61);
        wr8(command_window_map + 512 + at, 0x62);
        wr8(command_window_map + 514 + at, 0x63);
        for (i = 0; i != 4; i += 2) {
            wr8(command_window_map + 449 + at + i, WHITE);
        }
        for (i = 0; i != 4; i += 2) {
            wr8(command_window_map + 513 + at + i, WHITE);
        }
        inc8(gfx_work_1);
    }
    if (rd8(gfx_work_1) != 0) {
        now.a = BattleGfxAskCommandMap();
    }
    return now;
}

/* The help line names the enemy pointed at, with his hit points if a member can see them. Some
   enemies are named by $FF instead of their number. */
static struct r_a16_c name_enemy(struct r_a16_c now)
{
    u8 enemy = rd8(named_target);
    u16 i, record;
    bool with_points = false;

    now.c = enemy >= 3;
    if (!now.c) {
        return now;                             /* one of the party */
    }
    i = W(HI(now.a), enemy << 1);
    now.c = (enemy & 0x80) != 0;
    wr8(message_fighter, rd8(fighter_name_numbers + i));
    wr8(gfx_work_1, rd8(battler_record_places + i));
    wr8(gfx_work_1 + 1, rd8(battler_record_places + 1 + i));
    if (rd8(enemy_life_shown) != 0) {
        i = W(HI(now.a), rd8(named_target));
        with_points = rd8(hit_points_can_be_seen + i) != 0;
    }
    if (with_points) {
        record = rd16(gfx_work_1);
        for (i = 0; i != 4; i++) {
            wr8(message_hit_points + i, rd8(fighter_hp + record + i));
        }
    }
    i = W(HI(now.a), rd8(message_fighter));
    enemy = rd8(enemy_named_by_figure + i) != 0 ? 0xFF : rd8(named_target);
    if (with_points) {
        return BattleGfxHelp11Entry(W(HI(now.a), enemy), now.c);
    }
    return BattleGfxHelp12Entry(W(HI(now.a), enemy), now.c);
}

/* One target: a hand beside it. When the target was changed and stands near the top or the bottom,
   the help line goes to the other end of the picture. */
static struct r_a16_c one_target(struct r_a16_c now)
{
    enum { NEAR_TOP = 0x2D, NEAR_BOTTOM = 0x9C };
    u8 target = rd8(targets_shown);

    if (target & NOBODY) {
        return now;
    }
    wr8(named_target, target);
    now.c = point_at(W(HI(now.a), target), 0);
    if (rd8(open_window_kind) == 0) {
        now = name_enemy(now);
    }
    wr8(sprite_high_table, rd8(sprite_high_table) & 0xFE);
    if (rd8(target_changed) == 0) {
        return now;
    }
    wr8(target_changed, 0);
    if (rd8(one_target_only) == 0) {
        return now;
    }
    if (rd8(window_layout_wanted) == 0) {
        now.c = rd8(sprite_table + 1) >= NEAR_TOP;
        if (!now.c) {
            inc8(window_layout_wanted);
        }
    } else {
        now.c = rd8(sprite_table + 1) >= NEAR_BOTTOM;
        if (now.c) {
            wr8(window_layout_wanted, 0);
        }
    }
    return now;
}

/* A group of targets: one hand stays at the first, three others go through the list, three
   targets a frame. */
static struct r_a16_c many_targets(struct r_a16_c now)
{
    enum { GROUP = 3 };
    u8 target = rd8(targets_shown);
    u8 place;

    if (!(target & NOBODY)) {
        u8 far;

        point_at(W(HI(now.a), target), 0);
        far = rd8(sprite_high_table);
        wr8(sprite_high_table, far & rd8(sprite_near_masks));
    }
    wr16(gfx_work_2, 1);
    wr16(gfx_work_1, W(HI(now.a), rd8(target_hands_turn)));
    do {
        target = rd8(targets_shown + rd16(gfx_work_1));
        if (!(target & NOBODY)) {
            u16 hand;
            u8 far;

            point_at(W(HI(now.a), target), W(HI(now.a), rd8(gfx_work_2) << 2));
            hand = rd16(gfx_work_2);
            far = rd8(sprite_high_table);
            wr8(sprite_high_table, far & rd8(sprite_near_masks + hand));
        }
        inc8(gfx_work_1);
        place = rd8(gfx_work_1);
        if (place == GROUP || place == 2 * GROUP) {
            break;
        }
        inc8(gfx_work_2);
    } while (rd8(gfx_work_2) != 4);
    place = rd8(gfx_work_1);
    now.c = place >= 2 * GROUP;
    if (place == 2 * GROUP) {
        place = 0;
        now.a = 0;
    }
    wr8(target_hands_turn, place);
    return now;
}

static struct r_a16_c target_hands(struct r_a16_c now)
{
    if (rd8(no_target_mark) & 0x80) {
        return now;
    }
    if (rd8(open_window_kind) == 1) {
        BattleGfxClearTechHand();
    }
    set8(sprite_high_table, FAR_BITS);
    dress_hands(4);
    if (rd8(targets_shown + 1) & NOBODY) {
        return one_target(now);
    }
    return many_targets(now);
}

/*
 * @routine C1:17DD BattleGfxMenuHands
 * WHAT IT DOES: Places the battle menu's hands for this frame.
 * HOW: Without an active window they are moved off the screen. While a target is being picked they
 * point at the targets, and an enemy's name goes to the help line. In the tech window they point at
 * those who would take part in a combined tech; in the item window the hand and the arrows are
 * characters in the window's text, which is sent to video memory again if they changed. The
 * buttons are cleared in the end.
 * WAITS: no.
 * Entry: the high byte of A, and the carry. Exit: the same two as the last thing done leaves them.
 */
struct r_a16_c BattleGfxMenuHands(u16 a, bool c)
{
    struct r_a16_c now = { a, c };

    if (rd8(active_menu_member) & NOBODY) {
        hide_hands();
    } else if (rd8(picking_target) != 0) {
        now = target_hands(now);
    } else {
        u8 level = rd8(open_window_kind);

        if (level == 1) {
            now = tech_hands(now);
        } else if (level != 0) {
            now = item_hand(now);
        }
    }
    wr8(battle_presses, 0);
    wr8(battle_presses + 1, 0);
    return now;
}
