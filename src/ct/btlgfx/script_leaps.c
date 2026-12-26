/*
 * Battle animation scripts: the commands for leaps in an arc, the leap to a point and the dash
 * to the point in the air above half of its way, the waits that go with them, and the command
 * that remembers a point part of the way to another.
 */
#include "ct.h"

/*
 * Script 0 to 3 move one fighter of the action, script 4 all the targets together, and
 * scripts 8 to 15 the effect sprites 0 to 7. The figures' steps are words with 8 bits after
 * the point. `high` is the accumulator's upper half, which the bytes read into the lower half
 * leave alone and which is part of the indexes.
 */
enum {
    SCRIPT_TARGETS = 4, SCRIPT_SPRITES = 8,
    MOTION_LINE = 0, MOTION_HIGH_LEAP = 4
};

/* The command's operand. */
static u8 operand(u16 y, u16 n)
{
    return rd8(rd24(anim_script_pointer) + (u16)(y + n));
}

/* The steps across and down, worked out for a speed of 1, times the figure's speed.
   Hands back the accumulator's upper half. */
static u16 steps_times_speed(u32 speed)
{
    u16 high;

    wr8(product_factor_word, rd8(way_step_x));
    wr8(product_factor_word + 1, rd8(way_step_x + 1));
    wr8(product_factor_byte, rd8(speed));
    BattleGfxMultiplyWord();
    wr16(way_step_x, rd16(word_product));
    wr8(product_factor_word, rd8(way_step_y));
    wr8(product_factor_word + 1, rd8(way_step_y + 1));
    wr8(product_factor_byte, rd8(speed));
    high = BattleGfxMultiplyWord().a & 0xFF00;
    wr16(way_step_y, rd16(word_product));
    return high;
}

/* The script's point becomes the end of a way. */
static void way_to_point(void)
{
    wr8(way_end_x, rd8(script_point_x));
    wr8(way_end_y, rd8(script_point_y));
}

/* Takes 1 from a count kept in two bytes, a byte at a time. */
static void count_down(u32 low, u32 high)
{
    bool carry = true;

    wr8(low, sub8(rd8(low), 1, &carry));
    wr8(high, sub8(rd8(high), 0, &carry));
}

/*
 * @routine C1:672E BattleGfxScriptLeapMemory
 * WHAT IT DOES: Animation command: the figure leaps in an arc to the remembered point.
 * HOW: The arc bends upwards (mark 0); the rest is shared with the arc that bends down.
 * WAITS: no; the script stays on the command until the figure is there.
 * Entry: a, its high byte is handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptLeapMemory(u16 a)
{
    wr8(script_command_mode, 0);
    return BattleGfxScriptLeapToMemory(a);
}

/*
 * @routine C1:6730 BattleGfxScriptLeapToMemory
 * WHAT IT DOES: The leaps to the remembered point: makes it the aim.
 * HOW: Copies the remembered point to the script's point and goes on with the leap; the
 * command is 2 bytes long.
 * WAITS: no.
 * Entry: a, its high byte is handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptLeapToMemory(u16 a)
{
    wr8(script_point_x, rd8(script_memory_x));
    wr8(script_point_y, rd8(script_memory_y));
    wr8(gfx_work_11, 2);
    return BattleGfxScriptLeap(a);
}

/*
 * @routine C1:6743 BattleGfxScriptDipPoint
 * WHAT IT DOES: Animation command: the figure goes to a point in an arc that bends downwards.
 * HOW: Notes that the height counts downwards (mark 1) and goes on with the leap to a point.
 * WAITS: no; the script stays on the command until the figure is there.
 * Entry: a, its high byte is handed on; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptDipPoint(u16 a, u16 y)
{
    wr8(script_command_mode, 1);
    return BattleGfxScriptLeapToPoint(a, y);
}

/*
 * @routine C1:674A BattleGfxScriptDipMemory
 * WHAT IT DOES: Animation command: the figure goes to the remembered point in an arc that bends
 * downwards.
 * HOW: Notes that the height counts downwards (mark 1) and goes on with the leap to that point.
 * WAITS: no; the script stays on the command until the figure is there.
 * Entry: a, its high byte is handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptDipMemory(u16 a)
{
    wr8(script_command_mode, 1);
    return BattleGfxScriptLeapToMemory(a);
}

/* Sets a fighter off on the high leap. */
static void high_leap_fighter(u16 who)
{
    u8 place;
    u16 high, word, pair;

    wr16(gfx_work_1, who);
    place = rd8(fighter_x + who);
    wr8(way_start_x, place);
    wr8(fighter_from_x + who, place);
    place = rd8(fighter_y + who);
    wr8(way_start_y, place);
    wr8(fighter_from_y + who, place);
    way_to_point();
    BattleGfxAngleBetween();
    BattleGfxWayPeak();

    who = rd16(gfx_work_1);
    high = steps_times_speed(fighter_speed + who);
    word = high | (u8)(rd8(gfx_work_1) << 1);
    wr8(fighter_leap_height + word, 0);
    wr8(fighter_leap_height + 1 + word, 0);
    wr16(dividend, 0x7FFF);
    wr8(division_divisor, 0x80);
    BattleGfxDivide();

    who = rd16(gfx_work_1);
    wr8(fighter_goal_x + who, rd8(script_point_x));
    wr8(fighter_goal_y + who, rd8(script_point_y));
    wr8(fighter_step_countdown + who, 1);
    wr8(fighter_motion + who, MOTION_HIGH_LEAP);
    wr8(fighter_motion_over + who, 0);
    wr8(fighter_leap_part + who, 0);
    word = (u8)(who << 1);
    pair = (u8)(who << 2);
    wr16(fighter_step_x + word, rd16(way_step_x));
    wr16(fighter_step_y + word, rd16(way_step_y));
    wr16(fighter_gravity + word, rd16(division_quotient));
    {
        u16 rise = rd16(dividend);

        wr16(fighter_rise + pair, rise);
        wr16(fighter_first_rise + word, rise);
    }
    wr16(fighter_rise + 2 + pair, 0);
    wr16(fighter_moved_x + word, 0);
    wr16(fighter_moved_y + word, 0);
    wr16(fighter_height + pair, 0);
    wr16(fighter_height + 2 + pair, 0);
    wr16(fighter_falling + word, 0);
}

/* The same for the effect sprite of this script, which is also turned the way it leaps. */
static void high_leap_sprite(u16 high)
{
    u16 sprite = rd16(script_sprite);
    u16 word = high | (u8)(sprite << 1);
    u16 pair;
    u8 place, heading;

    place = rd8(sprite_x + word);
    wr8(way_start_x, place);
    wr8(sprite_from_x + sprite, place);
    place = rd8(sprite_y + word);
    wr8(way_start_y, place);
    wr8(sprite_from_y + sprite, place);
    way_to_point();
    BattleGfxAngleBetween();
    BattleGfxWayPeak();

    sprite = rd16(script_sprite);
    high = steps_times_speed(sprite_speed + sprite);
    word = high | (u8)(rd8(script_sprite) << 1);
    wr8(sprite_leap_height + word, 0);
    wr8(sprite_leap_height + 1 + word, 0);
    wr16(dividend, 0x7FFF);
    wr8(division_divisor, 0x80);
    high = BattleGfxDivide() & 0xFF00;

    sprite = rd16(script_sprite);
    heading = rd8(way_angle);
    wr8(sprite_walk_heading + sprite, heading);
    wr8(sprite_facing + sprite, rd8(facing_of_angle + (high | heading)));
    wr8(sprite_goal_x + sprite, rd8(script_point_x));
    wr8(sprite_goal_y + sprite, rd8(script_point_y));
    wr8(sprite_step_countdown + sprite, 1);
    wr8(sprite_motion + sprite, MOTION_HIGH_LEAP);
    wr8(sprite_motion_over + sprite, 0);
    wr8(sprite_leap_part + sprite, 0);
    word = (u8)(sprite << 1);
    pair = (u8)(sprite << 2);
    wr16(sprite_step_x + word, rd16(way_step_x));
    wr16(sprite_step_y + word, rd16(way_step_y));
    wr16(sprite_gravity + word, rd16(division_quotient));
    {
        u16 rise = rd16(dividend);

        wr16(sprite_rise + pair, rise);
        wr16(sprite_first_rise + word, rise);
    }
    wr16(sprite_rise + 2 + pair, 0);
    wr16(sprite_moved_x + word, 0);
    wr16(sprite_moved_y + word, 0);
    wr16(sprite_height + pair, 0);
    wr16(sprite_height + 2 + pair, 0);
    wr16(sprite_falling + word, 0);
}

/*
 * @routine C1:705A BattleGfxScriptHighLeap
 * WHAT IT DOES: Animation command: the figure sets off on a high leap to the point the operand
 * names. The script goes on at once.
 * HOW: The way and the steps are worked out from where it stands to the point, and with them
 * the point in the air above half of the way. The steps are taken times the figure's speed;
 * the rise starts at $7FFF and shrinks by a 128th of that a step. The targets together are not
 * moved. The figure is not yet marked as moving: the waits further on in the script do that.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptHighLeap(u16 a, u16 y)
{
    u8 point = operand(y, 1);
    u16 high = BattleGfxScriptPoint(W(HI(a), point)) & 0xFF00;
    u8 slot = rd8(anim_script_slot);

    if (slot >= SCRIPT_SPRITES) {
        high_leap_sprite(high);
        high = 0;
    } else if (slot != SCRIPT_TARGETS) {
        high_leap_fighter(high | rd8(action_fighters + (high | slot)));
        high = 0;
    }
    return BattleGfxScriptAdvance(high | 2);
}

/* Sets the effect sprite of this script off to the script's point in a straight line. */
static u16 dash_sprite(u16 high)
{
    u16 sprite = rd16(script_sprite);
    u16 word = high | (u8)(sprite << 1);
    u8 heading;

    wr8(way_start_x, rd8(sprite_x + word));
    wr8(way_start_y, rd8(sprite_y + word));
    way_to_point();
    BattleGfxAngleBetween();
    BattleGfxWaySteps();

    sprite = rd16(script_sprite);
    /* the longer of the two ways, by the speed: the number of steps */
    if (rd8(gfx_work_10) == 0) {
        wr8(dividend, rd8(way_length_x));
    } else {
        wr8(dividend, rd8(way_length_y));
    }
    wr8(dividend + 1, 0);
    wr8(division_divisor, rd8(sprite_speed + sprite));
    BattleGfxDivide();
    wr8(sprite_line_steps + sprite, rd8(division_quotient));
    high = steps_times_speed(sprite_speed + sprite);

    sprite = rd16(script_sprite);
    heading = rd8(way_angle);
    wr8(sprite_walk_heading + sprite, heading);
    wr8(sprite_heading + sprite, heading);
    wr8(sprite_facing + sprite, rd8(facing_of_angle + (high | heading)));
    wr8(sprite_goal_x + sprite, rd8(script_point_x));
    wr8(sprite_goal_y + sprite, rd8(script_point_y));
    wr8(sprite_step_countdown + sprite, 1);
    wr8(sprite_motion + sprite, MOTION_LINE);
    wr8(sprite_walked + sprite, 0);
    wr8(sprite_motion_over + sprite, 0);
    word = (u8)(sprite << 1);
    wr8(sprite_from_x + sprite, rd8(sprite_x + word));
    wr8(sprite_from_y + sprite, rd8(sprite_y + word));
    wr16(sprite_step_x + word, rd16(way_step_x));
    wr16(sprite_step_y + word, rd16(way_step_y));
    wr16(sprite_moved_x + word, 0);
    wr16(sprite_moved_y + word, 0);
    return BattleGfxLeapTiming(rd8(sprite_speed + word));
}

/*
 * @routine C1:720E BattleGfxScriptDashToPeak
 * WHAT IT DOES: Animation command: the figure sets off in a straight line to the point in the
 * air above half of the way of the last high leap, timed so that both arrive together. The
 * script goes on at once.
 * HOW: The way, the steps and the number of steps are worked out as for any straight move, then
 * the two waits (the leaper's and this one's) are set by the difference. The targets together
 * are not moved. For an effect sprite the speed handed to the timing is read with the sprite's
 * number doubled, so from the second sprite on it is another one's: the original's slip.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptDashToPeak(u16 a)
{
    u16 high = a & 0xFF00;
    u8 slot;

    wr8(script_point_x, rd8(leap_peak_x));
    wr8(script_point_y, rd8(leap_peak_y));
    slot = rd8(anim_script_slot);
    if (slot >= SCRIPT_SPRITES) {
        high = dash_sprite(high) & 0xFF00;
    } else if (slot != SCRIPT_TARGETS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        BattleGfxStartFighterLine(who);
        wr8(fighter_moving + who, 0);
        high = BattleGfxLeapTiming(rd8(fighter_speed + who)) & 0xFF00;
    }
    return BattleGfxScriptAdvance(high | 1);
}

/*
 * @routine C1:7313 BattleGfxLeapTiming
 * WHAT IT DOES: Sets the two waits so that the leap and the dash meet at the same time: whoever
 * needs fewer frames starts later.
 * HOW: The dash's length by its speed is its number of frames. The leap's number less that is
 * the dash's wait, and the leaper does not wait; if it would be below 0, the other way about.
 * WAITS: no.
 * Entry: the speed of the dash. Exit: 0.
 */
u16 BattleGfxLeapTiming(u8 speed)
{
    u16 leap, dash;

    wr8(division_divisor, speed);
    wr8(dividend, rd8(dash_wait));
    wr8(dividend + 1, 0);
    BattleGfxDivide();
    wr16(dash_wait, rd16(division_quotient));
    leap = rd16(leap_wait);
    dash = rd16(dash_wait);
    if (leap >= dash) {
        wr16(dash_wait, (u16)(leap - dash));
        wr16(leap_wait, 0);
    } else {
        dash = rd16(dash_wait);
        leap = rd16(leap_wait);
        wr16(leap_wait, (u16)(dash - leap));
        wr16(dash_wait, 0);
    }
    return 0;
}

/*
 * @routine C1:7349 BattleGfxScriptLeapWait
 * WHAT IT DOES: Animation command: the leaper waits for its moment and then does its high leap;
 * the script stays here until it is over.
 * HOW: Counts the leaper's wait down one a frame; when it is 0 it goes on with the command that
 * lets the figure move.
 * WAITS: no; the script itself stays on the command.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptLeapWait(u16 a)
{
    u8 left = rd8(leap_wait);

    left |= rd8(leap_wait + 1);
    if (left == 0) {
        return BattleGfxScriptMoveUntilDone(a & 0xFF00);
    }
    count_down(leap_wait, leap_wait + 1);
    return BattleGfxScriptLeapStay(a);
}

/*
 * @routine C1:7364 BattleGfxScriptMoveUntilDone
 * WHAT IT DOES: Animation command: lets the figure move the way that was set up and keeps the
 * script here until the motion reports its end.
 * HOW: Marks it as moving each frame. At the end both marks go to 0, so the same command can
 * be used again for the next part of the motion. For the targets together it goes on at once.
 * WAITS: no; the script itself stays on the command.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptMoveUntilDone(u16 a)
{
    u16 high = a & 0xFF00;
    u8 slot = rd8(anim_script_slot);

    if (slot >= SCRIPT_SPRITES) {
        u16 sprite = rd16(script_sprite);

        wr8(sprite_moving + sprite, 1);
        if (rd8(sprite_motion_over + sprite) == 0) {
            return BattleGfxScriptLeapStay(high);
        }
        wr8(sprite_moving + sprite, 0);
        wr8(sprite_motion_over + sprite, 0);
    } else if (slot != SCRIPT_TARGETS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        wr8(fighter_moving + who, 1);
        if (rd8(fighter_motion_over + who) == 0) {
            return BattleGfxScriptLeapStay(high);
        }
        wr8(fighter_moving + who, 0);
        wr8(fighter_motion_over + who, 0);
    }
    return BattleGfxScriptLeapOver(high);
}

/*
 * @routine C1:73A3 BattleGfxScriptLeapStay
 * WHAT IT DOES: The leap is not over: the script stays on the command.
 * HOW: Moves the script on by 0.
 * WAITS: no.
 * Entry: a, its high byte is handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptLeapStay(u16 a)
{
    return BattleGfxScriptAdvance(a & 0xFF00);
}

/*
 * @routine C1:73A8 BattleGfxScriptLeapOver
 * WHAT IT DOES: The motion is over: the script goes on after the command.
 * HOW: Moves the script on by the command's 1 byte.
 * WAITS: no.
 * Entry: a, its high byte is handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptLeapOver(u16 a)
{
    return BattleGfxScriptAdvance((a & 0xFF00) | 1);
}

/*
 * @routine C1:73AD BattleGfxScriptDashWait
 * WHAT IT DOES: Animation command: the dashing figure waits for its moment and then dashes; the
 * script stays here until it has arrived.
 * HOW: Counts the dash's wait down one a frame; when it is 0 the figure is marked as moving
 * until the motion reports its end. For the targets together it goes on at once.
 * WAITS: no; the script itself stays on the command.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptDashWait(u16 a)
{
    u16 high = a & 0xFF00;
    bool over = true;
    u8 left = rd8(dash_wait);

    left |= rd8(dash_wait + 1);
    if (left != 0) {
        count_down(dash_wait, dash_wait + 1);
        over = false;
    } else {
        u8 slot = rd8(anim_script_slot);

        if (slot >= SCRIPT_SPRITES) {
            u16 sprite = rd16(script_sprite);

            wr8(sprite_moving + sprite, 1);
            over = rd8(sprite_motion_over + sprite) != 0;
            if (over) {
                wr8(sprite_moving + sprite, 0);
            }
        } else if (slot != SCRIPT_TARGETS) {
            u16 who = high | rd8(action_fighters + (high | slot));

            wr8(fighter_moving + who, 1);
            over = rd8(fighter_motion_over + who) != 0;
            if (over) {
                wr8(fighter_moving + who, 0);
            }
        }
    }
    return BattleGfxScriptAdvance(high | (over ? 1 : 0));
}

/*
 * @routine C1:740B BattleGfxScriptRememberWayPoint
 * WHAT IT DOES: Animation command: remembers the point that lies so many dots from the figure
 * on the way to another point. Operands: how many dots, which point.
 * HOW: The point is worked out, then the way from the figure to it. The targets together have
 * no single place, and nothing is remembered for them.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptRememberWayPoint(u16 a, u16 y)
{
    u8 distance = operand(y, 1);
    u8 point = operand(y, 2);
    u16 high = BattleGfxScriptPoint(W(HI(a), point)) & 0xFF00;
    u8 slot;

    wr8(gfx_work_11, distance);
    slot = rd8(anim_script_slot);
    if (slot >= SCRIPT_SPRITES) {
        u16 word = high | (u8)(rd8(script_sprite) << 1);

        wr8(way_start_x, rd8(sprite_x + word));
        wr8(way_start_y, rd8(sprite_y + word));
        way_to_point();
        high = BattleGfxPointOnWay() & 0xFF00;
    } else if (slot != SCRIPT_TARGETS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        wr8(way_start_x, rd8(fighter_x + who));
        wr8(way_start_y, rd8(fighter_y + who));
        way_to_point();
        high = BattleGfxPointOnWay() & 0xFF00;
    }
    return BattleGfxScriptAdvance(high | 3);
}

/*
 * @routine C1:7468 BattleGfxPointOnWay
 * WHAT IT DOES: Works out and remembers the point a number of dots along a way.
 * HOW: The distance is measured along the longer of the two directions; the steps across and
 * down are added that many times. If the way is no longer than the distance, 0, 0 is
 * remembered. A distance of 0 counts as 256.
 * WAITS: no.
 * Entry: the way's start and end, and the distance, in the scratch bytes. Exit: a, only its
 * high byte counts.
 */
u16 BattleGfxPointOnWay(void)
{
    u16 high = BattleGfxWaySteps() & 0xFF00;
    u32 longer = rd8(gfx_work_10) == 0 ? way_length_x : way_length_y;
    u8 distance = rd8(gfx_work_11);
    u8 from;

    if (distance >= rd8(longer)) {
        wr8(script_memory_x, 0);
        wr8(script_memory_y, 0);
        return high;
    }
    wr16(gfx_work_1, 0);
    wr16(gfx_work_2, 0);
    do {
        u16 step = rd16(way_step_x);

        wr16(gfx_work_1, (u16)(step + rd16(gfx_work_1)));
        step = rd16(way_step_y);
        wr16(gfx_work_2, (u16)(step + rd16(gfx_work_2)));
    } while (dec8(gfx_work_11) != 0);
    from = rd8(way_start_x);
    wr8(script_memory_x, (u8)(from + rd8(gfx_work_1 + 1)));
    from = rd8(way_start_y);
    wr8(script_memory_y, (u8)(from + rd8(gfx_work_2 + 1)));
    return 0;
}
