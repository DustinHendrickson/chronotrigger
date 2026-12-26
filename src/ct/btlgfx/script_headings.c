/*
 * The animation scripts' commands that turn figures: the way a figure looks, and the direction it heads
 * in, of which there are 256 to a full circle.
 */
#include "ct.h"

enum {
    TARGETS_PART = 4,
    FIRST_SPRITE = 8,
    FIRST_SPRITE_NAMED = 10     /* operand from which on a sprite is named and not a fighter */
};

static u16 advance(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

/* The next command is run in the same frame. */
static u16 advance_at_once(u16 high, u8 length)
{
    inc8(script_run_on);
    return advance(high, length);
}

static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

static u16 fighter_of(u16 high, u8 part)
{
    return W(HI(high), rd8(action_fighters + W(HI(high), part)));
}

/* Turns a fighter to look the way the working byte asks for. */
static u16 turn_fighter(u16 fighter)
{
    u16 high;

    wr16(gfx_work_2, fighter);
    wr8(gfx_work_1, rd8(fighter_x + fighter));
    wr8(gfx_work_1 + 1, rd8(fighter_y + fighter));
    high = BattleGfxScriptFacing(W(HI(fighter), rd8(gfx_work_11)));
    fighter = rd16(gfx_work_2);
    wr8(fighter_facing + fighter, rd8(script_facing));
    return high;
}

/*
 * @routine C1:5FDE BattleGfxScriptTurn
 * WHAT IT DOES: The script's command that makes a figure look some way, such as towards the enemy.
 * HOW: The operand picks one of the ways to find a direction, which is asked for from the figure's place.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptTurn(u16 a, u16 y)
{
    u16 high = a;
    u8 part;

    wr8(gfx_work_11, script_byte((u16)(y + 1)));
    part = rd8(anim_script_slot);
    if (part >= FIRST_SPRITE) {
        u16 at = W(HI(high), rd8(script_sprite) << 1);

        wr8(gfx_work_1, rd8(sprite_x + at));
        wr8(gfx_work_1 + 1, rd8(sprite_y + at));
        high = BattleGfxScriptFacing(W(HI(high), rd8(gfx_work_11)));
        at = rd16(script_sprite);
        wr8(sprite_facing + at, rd8(script_facing));
    } else if (part == TARGETS_PART) {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_targets + i);

            if (fighter & 0x80) {
                break;
            }
            high = turn_fighter(W(HI(high), fighter));
        }
    } else {
        high = turn_fighter(fighter_of(high, part));
    }
    return advance(high, 2);
}

/*
 * Sets a direction for whom this part of the script is for. The part for all targets takes its fighters
 * from the list it is given.
 */
static u16 set_heading(u16 high, u32 heading, u32 targets)
{
    u8 part = rd8(anim_script_slot);

    if (part >= FIRST_SPRITE) {
        u16 sprite = rd16(script_sprite);

        wr8(sprite_heading + sprite, rd8(heading));
        return high;
    }
    if (part != TARGETS_PART) {
        u16 fighter = fighter_of(high, part);

        wr8(fighter_heading + fighter, rd8(heading));
        return high;
    }
    for (u16 i = 0;; i++) {
        u8 fighter = rd8(targets + i);

        if (fighter & 0x80) {
            return 0;
        }
        wr8(fighter_heading + fighter, rd8(heading));
    }
}

/*
 * @routine C1:6093 BattleGfxScriptHeadAs
 * WHAT IT DOES: The script's command that makes a figure head the same way as another.
 * HOW: The operand names one of the action's fighters, or from 10 on a sprite. For all targets the
 * original starts at the wrong place in the list, at the first helper: without helpers nothing is set.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptHeadAs(u16 a, u16 y)
{
    u16 high = a;
    u8 leader = script_byte((u16)(y + 1));

    if (leader < FIRST_SPRITE_NAMED) {
        wr8(gfx_work_1, rd8(fighter_heading + fighter_of(high, leader)));
    } else {
        wr8(gfx_work_1, rd8(sprite_heading + W(HI(high), leader - FIRST_SPRITE_NAMED)));
    }
    high = set_heading(high, gfx_work_1, action_fighters + 1);
    return advance_at_once(high, 2);
}

/*
 * @routine C1:60E6 BattleGfxScriptHeadAlong
 * WHAT IT DOES: The script's command that makes a figure head in the direction from one place to another.
 * HOW: The two operands each pick one of the ways to find a place, first where from, then where to. For all
 * targets it has the same mistake as the command before.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptHeadAlong(u16 a, u16 y)
{
    u16 high;

    wr8(heading_first_place, script_byte((u16)(y + 1)));
    high = BattleGfxScriptPoint(W(HI(a), script_byte((u16)(y + 2))));
    wr8(heading_goal_x, rd8(script_point_x));
    wr8(heading_goal_y, rd8(script_point_y));
    (void)BattleGfxScriptPoint(W(HI(high), rd8(heading_first_place)));
    wr8(way_start_x, rd8(script_point_x));
    wr8(way_start_y, rd8(script_point_y));
    wr8(way_end_x, rd8(heading_goal_x));
    wr8(way_end_y, rd8(heading_goal_y));
    high = BattleGfxAngleBetween();
    high = set_heading(high, way_angle, action_fighters + 1);
    return advance_at_once(high, 3);
}

static void add_to_heading(u32 heading)
{
    u8 value = rd8(heading);

    wr8(heading, value + rd8(gfx_work_1));
}

/*
 * @routine C1:6154 BattleGfxScriptHeadAside
 * WHAT IT DOES: The script's command that turns a figure's direction by an angle.
 * HOW: The operand is added. For all targets it has the same mistake as the two commands before.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptHeadAside(u16 a, u16 y)
{
    u16 high = a;
    u8 part;

    wr8(gfx_work_1, script_byte((u16)(y + 1)));
    part = rd8(anim_script_slot);
    if (part >= FIRST_SPRITE) {
        add_to_heading(sprite_heading + rd16(script_sprite));
    } else if (part == TARGETS_PART) {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_fighters + 1 + i);

            if (fighter & 0x80) {
                break;
            }
            add_to_heading(fighter_heading + fighter);
        }
    } else {
        add_to_heading(fighter_heading + fighter_of(high, part));
    }
    return advance_at_once(high, 2);
}

/*
 * @routine C1:6258 BattleGfxScriptHead
 * WHAT IT DOES: The script's command that sets a figure's direction.
 * HOW: The operand is the direction. This one finds the targets rightly.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptHead(u16 a, u16 y)
{
    u16 high;

    wr8(gfx_work_1, script_byte((u16)(y + 1)));
    high = set_heading(a, gfx_work_1, action_targets);
    return advance(high, 2);
}
