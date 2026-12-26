/*
 * The animation scripts' commands that send a figure to a place in a curve: it sets out in a direction
 * of its own and turns a little with every step until it heads for the place.
 */
#include "ct.h"

enum {
    TARGETS_PART = 4,
    FIRST_SPRITE = 8,
    MOTION_CURVE = 7,
    OWN_HEADING = 0xFF          /* an operand: set out the way the figure is heading already */
};

static u16 advance(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

static void aim_at_point(void)
{
    wr8(way_end_x, rd8(script_point_x));
    wr8(way_end_y, rd8(script_point_y));
}

/*
 * @routine C1:51EE BattleGfxScriptCurveTo
 * WHAT IT DOES: The script's command that sends a figure to a given place in a curve.
 * HOW: The first operand is the direction to set out in, the other two are the place. Runs on into the
 * common part.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptCurveTo(u16 a, u16 y)
{
    wr8(gfx_work_2, script_byte((u16)(y + 1)));
    wr8(script_point_x, script_byte((u16)(y + 2)));
    wr8(script_point_y, script_byte((u16)(y + 3)));
    wr8(gfx_work_11, 4);
    return BattleGfxScriptCurve(a);
}

/*
 * @routine C1:5205 BattleGfxScriptCurveToMark
 * WHAT IT DOES: The same, to the place the script has set aside.
 * HOW: The operand is the direction to set out in.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptCurveToMark(u16 a, u16 y)
{
    wr8(gfx_work_2, script_byte((u16)(y + 1)));
    wr8(script_point_x, rd8(script_memory_x));
    wr8(script_point_y, rd8(script_memory_y));
    wr8(gfx_work_11, 2);
    return BattleGfxScriptCurve(a);
}

/*
 * @routine C1:521C BattleGfxScriptCurveToPoint
 * WHAT IT DOES: The same, to a place named by its number, such as another fighter's.
 * HOW: The first operand is the direction, the second picks one of the ways to find a place.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptCurveToPoint(u16 a, u16 y)
{
    u16 high;

    wr8(gfx_work_2, script_byte((u16)(y + 1)));
    high = BattleGfxScriptPoint(W(HI(a), script_byte((u16)(y + 2))));
    wr8(gfx_work_11, 3);
    return BattleGfxScriptCurve(high);
}

/* The direction to set out in, as the command or the figure has it. */
static u8 first_heading(u32 own)
{
    u8 heading = rd8(gfx_work_2);

    return heading == OWN_HEADING ? rd8(own) : heading;
}

static void start_fighter(u16 fighter)
{
    u8 heading;

    wr8(way_start_x, rd8(fighter_x + fighter));
    wr8(way_start_y, rd8(fighter_y + fighter));
    aim_at_point();
    (void)BattleGfxAngleBetween();
    heading = first_heading(fighter_heading + fighter);
    wr8(fighter_homing_angle + fighter, heading);
    wr8(gfx_work_2, heading);
    wr8(fighter_homing_left + fighter, BattleGfxShorterTurn());
    wr8(fighter_step_countdown + fighter, 1);
    wr8(fighter_motion + fighter, MOTION_CURVE);
    wr8(fighter_walked + fighter, 0);
    wr8(fighter_motion_over + fighter, 0);
    wr8(fighter_homing_straight + fighter, 0);
    wr8(fighter_goal_x + fighter, rd8(script_point_x));
    wr8(fighter_goal_y + fighter, rd8(script_point_y));
    wr8(fighter_moving + fighter, 1);
}

static void start_sprite(u16 high, u16 sprite)
{
    u16 at = W(HI(high), sprite << 1);
    u8 heading;

    wr8(way_start_x, rd8(sprite_x + at));
    wr8(way_start_y, rd8(sprite_y + at));
    wr8(sprite_x + 1 + at, 0);
    wr8(sprite_y + 1 + at, 0);
    aim_at_point();
    (void)BattleGfxAngleBetween();
    heading = first_heading(sprite_heading + sprite);
    wr8(sprite_homing_angle + sprite, heading);
    wr8(gfx_work_2, heading);
    wr8(sprite_homing_left + sprite, BattleGfxShorterTurn());
    wr8(sprite_step_countdown + sprite, 1);
    wr8(sprite_motion + sprite, MOTION_CURVE);
    wr8(sprite_walked + sprite, 0);
    wr8(sprite_motion_over + sprite, 0);
    wr8(sprite_homing_straight + sprite, 0);
    wr8(sprite_goal_x + sprite, rd8(script_point_x));
    wr8(sprite_goal_y + sprite, rd8(script_point_y));
    wr8(sprite_moving + sprite, 1);
}

/* Moves all targets. True once each of them is there. */
static bool targets_arrived(void)
{
    u8 fighter;

    wr16(gfx_work_1, 0);
    for (;;) {
        fighter = rd8(action_targets + rd16(gfx_work_1));
        if (fighter & 0x80) {
            return false;
        }
        if (rd8(fighter_moving + fighter) != 0) {
            break;
        }
        start_fighter(fighter);
        inc8(gfx_work_1);
    }
    wr8(gfx_work_3, 0);
    while (!((fighter = rd8(action_targets + rd16(gfx_work_1))) & 0x80)) {
        if (rd8(fighter_motion_over + fighter) != 0) {
            wr8(fighter_moving + fighter, 0);
        } else {
            inc8(gfx_work_3);
        }
        inc8(gfx_work_1);
    }
    return rd8(gfx_work_3) == 0;
}

/*
 * @routine C1:522B BattleGfxScriptCurve
 * WHAT IT DOES: The common part of the commands that send a figure somewhere in a curve. The script
 * stays at the command until the figure is there.
 * HOW: The first time it sets the motion going; the frame's work carries it on and says when it is
 * over. Of all targets, those behind the first use the first one's direction when the command leaves
 * it to the figures. When some of them have arrived before others, they are set going again, since
 * their mark is taken back at once.
 * WAITS: no.
 * Entry: A's high byte; direction, place and the command's length in the working places.
 * Exit: A's high byte.
 */
u16 BattleGfxScriptCurve(u16 a)
{
    u8 part = rd8(anim_script_slot);
    u16 who;

    if (part >= FIRST_SPRITE) {
        who = rd16(script_sprite);
        if (rd8(sprite_moving + who) == 0) {
            start_sprite(a, who);
            return advance(0, 0);
        }
        who = rd16(script_sprite);
        if (rd8(sprite_motion_over + who) == 0) {
            return advance(a, 0);
        }
        wr8(sprite_moving + who, 0);
        return advance(a, rd8(gfx_work_11));
    }
    if (part == TARGETS_PART) {
        return advance(0, targets_arrived() ? rd8(gfx_work_11) : 0);
    }
    who = W(HI(a), rd8(action_fighters + W(HI(a), part)));
    if (rd8(fighter_moving + who) == 0) {
        start_fighter(who);
        return advance(0, 0);
    }
    if (rd8(fighter_motion_over + who) == 0) {
        return advance(a, 0);
    }
    wr8(fighter_moving + who, 0);
    return advance(0, rd8(gfx_work_11));
}

/*
 * @routine C1:53B0 BattleGfxShorterTurn
 * WHAT IT DOES: Tells which way round is shorter from the direction a figure sets out in to the
 * direction of its goal.
 * HOW: Compares the quarters of the circle both are in: next to each other, the answer is clear;
 * opposite, the exact angles decide.
 * WAITS: no.
 * Entry: the two angles in the working places. Exit: 0 to let the angle grow, 1 to let it shrink.
 */
u8 BattleGfxShorterTurn(void)
{
    u8 goal, start, away, angle;

    wr8(gfx_work_4, BattleGfxOver64(rd8(way_angle)).a);
    start = BattleGfxOver64(rd8(gfx_work_2)).a;
    wr8(gfx_work_4 + 1, start);
    if (start == rd8(gfx_work_4)) {
        angle = rd8(gfx_work_2);
        return angle >= rd8(way_angle) ? 1 : 0;
    }
    start = rd8(gfx_work_4 + 1);
    goal = rd8(gfx_work_4);
    away = (u8)(goal - start) & 3;
    if (away == 1) {
        return 0;
    }
    if (away == 3) {
        return 1;
    }
    angle = (u8)(rd8(gfx_work_2) + 0x80);
    return angle < rd8(way_angle) ? 1 : 0;
}
