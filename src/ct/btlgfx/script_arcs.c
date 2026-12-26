/* The animation scripts' commands that let a figure leap to a place in an arc. */
#include "ct.h"

enum {
    TARGETS_PART = 4,
    FIRST_SPRITE = 8,
    MOTION_ARC = 1,
    LONG_LEAP_POINT = 0x9C,     /* the two commands whose leap goes four times as far as is worked out */
    LONG_LEAP_MARK = 0x9D
};

static u16 advance(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

/*
 * @routine C1:6299 BattleGfxScriptLeapPoint
 * WHAT IT DOES: The script's command that lets a figure leap to a place named by its number, such as
 * another fighter's.
 * HOW: Sets the arc to go upwards and runs on into the next. A second command does the same with a
 * leap of four times the steps.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptLeapPoint(u16 a, u16 y)
{
    wr8(script_command_mode, 0);
    return BattleGfxScriptLeapToPoint(a, y);
}

/*
 * @routine C1:629B BattleGfxScriptLeapToPoint
 * WHAT IT DOES: Reads the operands of the leaps to a numbered place.
 * HOW: The first is how high, the second picks one of the ways to find a place.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptLeapToPoint(u16 a, u16 y)
{
    u16 high;

    wr8(gfx_work_7, script_byte((u16)(y + 1)));
    high = BattleGfxScriptPoint(W(HI(a), script_byte((u16)(y + 2))));
    wr8(gfx_work_11, 3);
    return BattleGfxScriptLeap(high);
}

static bool long_leap(void)
{
    u8 command = rd8(anim_script_command);

    return command == LONG_LEAP_POINT || command == LONG_LEAP_MARK;
}

static void step_times_speed(u32 step, u32 speed)
{
    wr8(product_factor_word, rd8(step));
    wr8(product_factor_word + 1, rd8(step + 1));
    wr8(product_factor_byte, rd8(speed));
    (void)BattleGfxMultiplyWord();
    wr16(step, rd16(word_product));
}

/* Measures the way to the place the command named. */
static void measure_leap(void)
{
    wr8(way_end_x, rd8(script_point_x));
    wr8(way_end_y, rd8(script_point_y));
    if (long_leap()) {
        BattleGfxWayQuarter();
    }
    (void)BattleGfxAngleBetween();
    (void)BattleGfxWaySteps();
}

/* The number of steps of the leap, and how far one goes across and down. */
static void divide_leap(u32 speed, u32 steps, u32 downwards)
{
    u8 count;

    wr8(dividend, rd8(rd8(gfx_work_10) == 0 ? way_length_x : way_length_y));
    wr8(dividend + 1, 0);
    wr8(division_divisor, rd8(speed));
    (void)BattleGfxDivide();
    wr8(steps, rd8(division_quotient));
    if (long_leap()) {
        count = rd8(steps);
        wr8(steps, (u8)(count << 2));
    }
    wr8(downwards, rd8(script_command_mode));
    step_times_speed(way_step_x, speed);
    step_times_speed(way_step_y, speed);
}

/*
 * The speed the leap rises with at first, and what it loses with every step: that speed divided by half
 * the way's length.
 */
static void measure_rise(u32 height)
{
    u8 setting = rd8(gfx_work_7);

    wr8(height, setting);
    wr8(height + 1, 0);
    wr16(dividend, setting == 2 ? 0x7FFF : 0xFFFF);
    wr8(division_divisor, rd8(gfx_work_3));
    (void)BattleGfxDivide();
}

static void keep_length(void)
{
    u16 part = rd16(anim_script_slot);

    wr8(script_part_move_length + part, rd8(gfx_work_11));
}

static void start_fighter(u16 fighter)
{
    u16 word, pair;
    u8 place;

    wr16(gfx_work_1, fighter);
    place = rd8(fighter_x + fighter);
    wr8(way_start_x, place);
    wr8(fighter_from_x + fighter, place);
    place = rd8(fighter_y + fighter);
    wr8(way_start_y, place);
    wr8(fighter_from_y + fighter, place);
    measure_leap();
    fighter = rd16(gfx_work_1);
    divide_leap(fighter_speed + fighter, fighter_leap_steps + fighter, fighter_leap_downwards + fighter);
    measure_rise(fighter_leap_height + (u8)(rd8(gfx_work_1) << 1));
    fighter = rd16(gfx_work_1);
    wr8(fighter_facing + fighter, rd8(facing_of_angle + rd8(way_angle)));
    wr8(fighter_goal_x + fighter, rd8(script_point_x));
    wr8(fighter_goal_y + fighter, rd8(script_point_y));
    wr8(fighter_step_countdown + fighter, 1);
    wr8(fighter_motion + fighter, MOTION_ARC);
    wr8(fighter_motion_over + fighter, 0);
    word = (u8)(fighter << 1);
    pair = (u8)(word << 1);
    wr16(fighter_step_x + word, rd16(way_step_x));
    wr16(fighter_step_y + word, rd16(way_step_y));
    wr16(fighter_gravity + word, rd16(division_quotient));
    wr16(fighter_rise + pair, rd16(dividend));
    wr16(fighter_first_rise + word, rd16(dividend));
    wr16(fighter_rise + 2 + pair, 0);
    wr16(fighter_moved_x + word, 0);
    wr16(fighter_moved_y + word, 0);
    wr16(fighter_height + pair, 0);
    wr16(fighter_height + 2 + pair, 0);
    wr16(fighter_falling + word, 0);
    keep_length();
    wr8(fighter_moving + fighter, 1);
}

static void start_sprite(u16 high, u16 sprite)
{
    u16 at = W(HI(high), sprite << 1);
    u16 word, pair;
    u8 place;

    place = rd8(sprite_x + at);
    wr8(way_start_x, place);
    wr8(sprite_from_x + sprite, place);
    place = rd8(sprite_y + at);
    wr8(way_start_y, place);
    wr8(sprite_from_y + sprite, place);
    measure_leap();
    sprite = rd16(script_sprite);
    divide_leap(sprite_speed + sprite, sprite_leap_steps + sprite, sprite_leap_downwards + sprite);
    measure_rise(sprite_leap_height + (u8)(rd8(script_sprite) << 1));
    sprite = rd16(script_sprite);
    at = rd8(way_angle);
    wr8(sprite_walk_heading + sprite, LO(at));
    wr8(sprite_facing + sprite, rd8(facing_of_angle + at));
    wr8(sprite_goal_x + sprite, rd8(script_point_x));
    wr8(sprite_goal_y + sprite, rd8(script_point_y));
    wr8(sprite_step_countdown + sprite, 1);
    wr8(sprite_motion + sprite, MOTION_ARC);
    wr8(sprite_motion_over + sprite, 0);
    word = (u8)(sprite << 1);
    pair = (u8)(word << 1);
    wr16(sprite_step_x + word, rd16(way_step_x));
    wr16(sprite_step_y + word, rd16(way_step_y));
    wr16(sprite_gravity + word, rd16(division_quotient));
    wr16(sprite_rise + pair, rd16(dividend));
    wr16(sprite_first_rise + word, rd16(dividend));
    wr16(sprite_rise + 2 + pair, 0);
    wr16(sprite_moved_x + word, 0);
    wr16(sprite_moved_y + word, 0);
    wr16(sprite_height + pair, 0);
    wr16(sprite_height + 2 + pair, 0);
    wr16(sprite_falling + word, 0);
    keep_length();
    wr8(sprite_moving + sprite, 1);
}

/*
 * @routine C1:62AA BattleGfxScriptLeap
 * WHAT IT DOES: The common part of the commands that let a figure leap to a place in an arc. The
 * script stays at the command until the figure is there.
 * HOW: The first time it works out the steps along the ground, as for a straight line, and the leap:
 * the speed it begins to rise with, and half the way's length into it as what each step takes off. The
 * frame's work does the rest. The two commands for a long leap work this out for a quarter of the way
 * and then make four times the steps. For all targets the command does nothing and goes on by
 * the length kept last.
 * WAITS: no.
 * Entry: A's high byte; height, place, direction of the arc and the command's length in the working
 * places. Exit: A's high byte.
 */
u16 BattleGfxScriptLeap(u16 a)
{
    u8 part = rd8(anim_script_slot);
    u16 who;

    if (part >= FIRST_SPRITE) {
        who = rd16(script_sprite);
        if (rd8(sprite_moving + who) == 0) {
            start_sprite(a, who);
            return advance(0, 0);
        }
        if (rd8(sprite_motion_over + who) == 0) {
            return advance(a, 0);
        }
        wr8(sprite_moving + who, 0);
    } else if (part != TARGETS_PART) {
        who = W(HI(a), rd8(action_fighters + W(HI(a), part)));
        if (rd8(fighter_moving + who) == 0) {
            start_fighter(who);
            return advance(0, 0);
        }
        if (rd8(fighter_motion_over + who) == 0) {
            return advance(a, 0);
        }
        wr8(fighter_moving + who, 0);
    }
    return advance(a, rd8(script_part_move_length + rd16(anim_script_slot)));
}
