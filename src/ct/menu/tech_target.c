/* Using a tech outside battle: choosing whom it is for, and the figures that show it. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and a window list (bank FF). */
enum {
    SEND_TARGETS_1 = VER(0xBECE, 0xFCAD),
    SEND_TARGETS_2 = VER(0xBED5, 0xFD1D),
    SEND_BOTTOM_LINE = 0xFC3E,
    WINDOWS_TARGET = VER(0xC056, 0xBE7A)
};
enum { PAD_UP = 0x08 };
/* What the tech or item is good for. */
enum { FOR_ALL = 0x08, HEALS_POINTS = 0x80, HEALS_MAGIC = 0x40 };
/* The page of the last of the figures' eight slots. */
enum { LAST_FIGURE = 0x19C0 };

/*
 * @routine C2:B823 MenuTechCheckTarget
 * WHAT IT DOES: While the target of a tech is chosen: finds out whether the tech can be used on the member
 * under the cursor.
 * HOW: It has to do something for the target, and its user must have the magic points. $0DBC is 0 for no.
 * WAITS: no.
 * Entry: A's high byte is only handed on; the user's place at $0F4D, the cost at $0F4F. Exit: the user's
 * magic points.
 */
u8 MenuTechCheckTarget(u16 a)
{
    u8 user, points;

    a = MenuTargetMove(a);
    user = rd8(tech_user_row);
    wr8(member_row, user);
    (void)MenuCopyChosenMember_x16(W(HI(a), user));
    points = rd8(member_copy + 7);
    if (points < rd8(tech_cost)) {
        wr8(target_can_use, 0);
    }
    return points;
}

/*
 * @routine C2:B83E MenuTargetMove
 * WHAT IT DOES: Keeps the cursor on the party while a target is chosen, and checks the one it is on.
 * HOW: Past the last member it goes to the first, or to the last when up was pressed. A tech or item for
 * all has no choice.
 * WAITS: no.
 * Entry: A's high byte is only handed on; the first target's cursor place at $0DBB. Exit: only the high
 * byte of A means anything: what the check left.
 */
u16 MenuTargetMove(u16 a)
{
    if (!(rd8(effect_kind) & FOR_ALL)) {
        u8 place = rd8(menu_cursor);

        place = (u8)(place - rd8(target_first_row));
        if (place >= rd8(party_count)) {
            if (rd8(pressed_directions) & PAD_UP) {
                place = (u8)(rd8(party_count) - 1);
                place = (u8)(place + rd8(target_first_row));
            } else {
                place = rd8(target_first_row);
            }
            wr8(menu_cursor, place);
        }
    }
    a = MenuTargetCheck(a);
    wr8(figure_tiles_limit, 2);
    return W(HI(a), 2);
}

/*
 * @routine C2:B870 MenuTargetCheck
 * WHAT IT DOES: Says whether a tech or item would do anything for the target, or for anyone if it is for
 * all.
 * HOW: Hit points or magic points below their highest count, as far as the tech or item heals them. For
 * all: every member until one is found. The answer in $0DBC: bit 1 hit points, bit 0 magic points. A sound
 * when the cursor has moved.
 * WAITS: no.
 * Entry: A's high byte is only handed on. Exit: only the high byte of A means anything: that of the hit
 * points where they were looked at, else what loading the member left.
 */
u16 MenuTargetCheck(u16 a)
{
    u8 place, before;

    wr8(target_can_use, 0);
    place = rd8(menu_cursor);
    place = (u8)(place - rd8(target_first_row));
    wr8(member_row, place);
    before = rd8(target_row);
    wr8(target_row, place);
    if (place != before && !(rd8(effect_kind) & FOR_ALL)) {
        (void)MenuCursorSound(a);
    }
    wr8(menu_work, 1);
    if (rd8(effect_kind) & FOR_ALL) {
        wr8(menu_work, rd8(party_count));
        wr8(member_row, 0);
    }
    do {
        u16 member;

        a = MenuCopyChosenMember_x16(a);
        member = rd16(member_record_place);
        if (rd8(effect_kind) & HEALS_POINTS) {
            a = rd16(menu_work + 3 + member);
            if (a < rd16(record_most_hit_points + member)) {
                inc8(target_can_use);
            }
        }
        wr8(target_can_use, (u8)(rd8(target_can_use) << 1));
        if (rd8(effect_kind) & HEALS_MAGIC) {
            u8 points = rd8(menu_work + 7 + member);

            if (points < rd8(menu_work + 9 + member)) {
                inc8(target_can_use);
            }
        }
        if (rd8(target_can_use) != 0) {
            break;
        }
        inc8(member_row);
    } while (dec8(menu_work) != 0);
    return a;
}

/*
 * @routine C2:B9E1 MenuTechShowUser
 * WHAT IT DOES: Shows the figure of the member whose techs are listed beside the list.
 * HOW: The last of the figures' slots is set up from its start.
 * WAITS: no.
 * Entry: A's high byte is only handed on. Exit: nothing.
 */
void MenuTechShowUser(u16 a)
{
    u8 position;

    wr8(figure_tiles_limit, 2);
    position = rd8(tech_member_cursor);
    position = (u8)(position + rd8(tech_member_scroll));
    wr8(member_row, position);
    (void)MenuCopyChosenMember_x16(W(HI(a), position));
    wr8(casting_figure_pose, 0);
    wr8(casting_figure_kind, 0);
    wr8(casting_figure_hidden, 0);
    wr16(casting_figure_place, VER(0x1C38, 0x2438));
    MenuTechLoadUserFigure();
}

/*
 * @routine C2:BA09 MenuTechLoadUserFigure
 * WHAT IT DOES: Gives the last figure slot the character who is looked at.
 * HOW: The colours are those of the character's own slot. The figure's data are only loaded when the
 * character changes.
 * WAITS: no.
 * Entry: the member's record in the work copy. Exit: nothing.
 */
void MenuTechLoadUserFigure(void)
{
    u8 character;

    (void)MenuFigureSlot(rd8(member_copy));
    wr8(casting_figure_colours, rd8(figure_colours + rd16(figure_slot_offset)));
    character = rd8(member_copy);
    if (character != rd8(casting_figure)) {
        wr8(casting_figure, character);
        MenuFigureLoad(LAST_FIGURE);
    }
}

/*
 * @routine C2:BE79 MenuTechOpenTargets
 * WHAT IT DOES: Shows the party to choose from when a tech is used in the menu, and again after it was
 * used.
 * HOW: The user's panel with the points that are left, the edge of the window at the bottom, then the
 * members and their figures.
 * WAITS: one frame.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechOpenTargets(void)
{
    u16 position = rd16(tech_member_cursor);

    position = (u16)(position + rd16(tech_member_scroll)) & 0x00FF;
    wr16(member_row, position);
    (void)MenuCopyChosenMember_a16x16(position);
    MenuTechCost_a16x16();
    wr16(text_tile, 0);
    wr16(tile_map_place, VER(0x2ECA, 0x2ECC));
    MenuTechDrawMember();
    MenuTaskPause_a16x16();
    wr16(tech_info_line, 0x20C7);
    move_up(tech_info_line + 2, tech_info_line, 0x16);
    wr8(figure_tiles_limit, 3);
    MenuTechDrawTargets();
    wr8(target_can_use, 0);
    (void)MenuQueueTransfer(SEND_TARGETS_1);
    (void)MenuQueueTransfer(SEND_TARGETS_2);
#if !JP
    (void)MenuQueueTransfer(SEND_BOTTOM_LINE);
#endif
}

/*
 * @routine C2:BEDC MenuTechDrawTargets
 * WHAT IT DOES: Draws the active members a tech can be used on, with their vitals and figures.
 * HOW: Each one gets a panel four lines below the last and a figure at a place from a table; one who has
 * few hit points is shown on the knees. The limit is looked up by the place in the party here and by the
 * character elsewhere, so it can be that of another member.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechDrawTargets(void)
{
    enum { TARGET_LINES = 0x0100, POSE_ON_KNEES = 0x12 };
    u16 a = 0x3662;
    u8 next;

    wr16(tile_map_place, a);
    wr16(member_row, 0);
    do {
        u16 slot, place, limit;
        bool well;

        a = MenuCopyChosenMember_a16x16(a);
        if ((a | rd16(menu_zero)) != 0) {
            break;
        }
        MenuNameAndColour();
        (void)MenuCommandsRun(WINDOWS_TARGET);
        slot = MenuFigureSlot_a16(LO(rd16(member_copy)));
        place = (u16)(rd16(member_row) << 1);
        wr16(figure_place + slot, rd16(tech_target_places + place));
        wr16(tile_map_place, (u16)(rd16(tile_map_place) + TARGET_LINES));
        limit = rd16(low_hit_points + place);
        well = limit < rd16(member_copy + 3);
        wr8(figure_hidden + slot, 0);
        wr8(figure_pose + slot, well ? 0 : POSE_ON_KNEES);
        inc8(member_row);
        next = rd8(member_row);
        a = W(HI(limit), next);
    } while (next != rd8(party_count));
}
