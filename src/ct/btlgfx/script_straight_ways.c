/* The animation scripts' commands that move a figure in a straight line to a place. */
#include "ct.h"

enum {
    TARGETS_PART = 4,
    FIRST_SPRITE = 8,
    MOTION_LINE = 0
};

static u16 advance(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

/* The place the command named is where the line ends. */
static void aim_at_point(void)
{
    wr8(way_end_x, rd8(script_point_x));
    wr8(way_end_y, rd8(script_point_y));
}

static void step_times_speed(u32 step, u32 speed)
{
    wr8(product_factor_word, rd8(step));
    wr8(product_factor_word + 1, rd8(step + 1));
    wr8(product_factor_byte, rd8(speed));
    (void)BattleGfxMultiplyWord();
    wr16(step, rd16(word_product));
}

/* How many steps the line takes at the figure's speed, and how far one goes across and down. */
static void divide_line(u32 speed, u32 steps)
{
    wr8(dividend, rd8(rd8(gfx_work_10) == 0 ? way_length_x : way_length_y));
    wr8(dividend + 1, 0);
    wr8(division_divisor, rd8(speed));
    (void)BattleGfxDivide();
    wr8(steps, rd8(division_quotient));
    step_times_speed(way_step_x, speed);
    step_times_speed(way_step_y, speed);
}

/*
 * @routine C1:4FBF BattleGfxScriptGoTo
 * WHAT IT DOES: The script's command that moves a figure in a straight line to a given place.
 * HOW: The place is the two operands. Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptGoTo(u16 a, u16 y)
{
    wr8(script_point_x, script_byte((u16)(y + 1)));
    wr8(script_point_y, script_byte((u16)(y + 2)));
    wr8(gfx_work_11, 3);
    return BattleGfxScriptGo(a);
}

/*
 * @routine C1:4FD1 BattleGfxScriptGoToMark
 * WHAT IT DOES: The same, to the place the script has set aside.
 * HOW: The command has no operands.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptGoToMark(u16 a)
{
    wr8(script_point_x, rd8(script_memory_x));
    wr8(script_point_y, rd8(script_memory_y));
    wr8(gfx_work_11, 1);
    return BattleGfxScriptGo(a);
}

/*
 * @routine C1:4FE3 BattleGfxScriptGoToPoint
 * WHAT IT DOES: The same, to a place named by its number, such as another fighter's.
 * HOW: The operand picks one of the ways to find a place.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptGoToPoint(u16 a, u16 y)
{
    u16 high = BattleGfxScriptPoint(W(HI(a), script_byte((u16)(y + 1))));

    wr8(gfx_work_11, 2);
    return BattleGfxScriptGo(high);
}

/* The command is over: on by the length kept when the motion began. */
static u16 leave_command(u16 high)
{
    return advance(high, rd8(script_part_move_length + rd16(anim_script_slot)));
}

static void keep_length(void)
{
    u16 part = rd16(anim_script_slot);

    wr8(script_part_move_length + part, rd8(gfx_work_11));
}

/* Sets a sprite of the effect going. */
static void start_sprite(u16 high, u16 sprite)
{
    u16 at = W(HI(high), sprite << 1);

    wr8(way_start_x, rd8(sprite_x + at));
    wr8(way_start_y, rd8(sprite_y + at));
    aim_at_point();
    (void)BattleGfxAngleBetween();
    (void)BattleGfxWaySteps();
    sprite = rd16(script_sprite);
    divide_line(sprite_speed + sprite, sprite_line_steps + sprite);
    sprite = rd16(script_sprite);
    at = rd8(way_angle);
    wr8(sprite_walk_heading + sprite, LO(at));
    wr8(sprite_heading + sprite, LO(at));
    wr8(sprite_facing + sprite, rd8(facing_of_angle + at));
    wr8(sprite_goal_x + sprite, rd8(script_point_x));
    wr8(sprite_goal_y + sprite, rd8(script_point_y));
    wr8(sprite_step_countdown + sprite, 1);
    wr8(sprite_motion + sprite, MOTION_LINE);
    wr8(sprite_walked + sprite, 0);
    wr8(sprite_motion_over + sprite, 0);
    at = (u8)(sprite << 1);
    wr8(sprite_from_x + sprite, rd8(sprite_x + at));
    wr8(sprite_from_y + sprite, rd8(sprite_y + at));
    wr16(sprite_step_x + at, rd16(way_step_x));
    wr16(sprite_step_y + at, rd16(way_step_y));
    wr16(sprite_moved_x + at, 0);
    wr16(sprite_moved_y + at, 0);
    keep_length();
    wr8(sprite_moving + sprite, 1);
}

/*
 * @routine C1:4FED BattleGfxScriptGo
 * WHAT IT DOES: The common part of the commands that move a figure in a straight line. The script
 * stays at the command until the figure is there.
 * HOW: The first time it sets the motion going, which the frame's work then carries on; after that it
 * looks whether the motion is over. For all targets it only sets them going and moves on at once.
 * WAITS: no.
 * Entry: A's high byte; the place and the command's length in the working places. Exit: A's high byte.
 */
u16 BattleGfxScriptGo(u16 a)
{
    u16 high = a;
    u8 part = rd8(anim_script_slot);
    u16 who;

    if (part >= FIRST_SPRITE) {
        who = rd16(script_sprite);
        if (rd8(sprite_moving + who) == 0) {
            start_sprite(high, who);
            return advance(0, 0);
        }
        if (rd8(sprite_motion_over + who) == 0) {
            return advance(high, 0);
        }
        wr8(sprite_moving + who, 0);
        return leave_command(high);
    }
    if (part == TARGETS_PART) {
        high = 0;
        wr16(gfx_work_1, 0);
        for (;;) {
            u8 fighter = rd8(action_targets + rd16(gfx_work_1));

            if (fighter & 0x80) {
                break;
            }
            high = BattleGfxStartFighterLine(W(HI(high), fighter));
            inc8(gfx_work_1);
        }
        keep_length();
        return leave_command(high);
    }
    who = W(HI(high), rd8(action_fighters + W(HI(high), part)));
    if (rd8(fighter_moving + who) == 0) {
        high = BattleGfxStartFighterLine(who);
        keep_length();
        return advance(high, 0);
    }
    if (rd8(fighter_motion_over + who) == 0) {
        return advance(high, 0);
    }
    wr8(fighter_moving + who, 0);
    return leave_command(high);
}

/*
 * @routine C1:5135 BattleGfxStartFighterLine
 * WHAT IT DOES: Sets a fighter going in a straight line to the place a command named, and turns him
 * that way.
 * HOW: The longer side of the way, divided by his speed, is the number of steps; the step across and
 * the step down are kept with 8 bits after the point.
 * WAITS: no.
 * Entry: the fighter. Exit: A's high byte zero.
 */
u16 BattleGfxStartFighterLine(u16 x)
{
    u16 fighter, at;
    u8 place;

    wr16(gfx_work_4, x);
    place = rd8(fighter_x + x);
    wr8(way_start_x, place);
    wr8(fighter_from_x + x, place);
    place = rd8(fighter_y + x);
    wr8(way_start_y, place);
    wr8(fighter_from_y + x, place);
    aim_at_point();
    (void)BattleGfxAngleBetween();
    (void)BattleGfxWaySteps();
    fighter = rd16(gfx_work_4);
    divide_line(fighter_speed + fighter, fighter_line_steps + fighter);
    fighter = rd16(gfx_work_4);
    wr8(fighter_facing + fighter, rd8(facing_of_angle + rd8(way_angle)));
    wr8(fighter_goal_x + fighter, rd8(script_point_x));
    wr8(fighter_goal_y + fighter, rd8(script_point_y));
    wr8(fighter_step_countdown + fighter, 1);
    wr8(fighter_motion_over + fighter, 0);
    wr8(fighter_motion + fighter, MOTION_LINE);
    at = (u8)(fighter << 1);
    wr16(fighter_step_x + at, rd16(way_step_x));
    wr16(fighter_step_y + at, rd16(way_step_y));
    wr16(fighter_moved_x + at, 0);
    wr16(fighter_moved_y + at, 0);
    wr8(fighter_moving + fighter, 1);
    return 0;
}
