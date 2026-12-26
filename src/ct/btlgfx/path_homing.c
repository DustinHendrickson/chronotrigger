/*
 * Paths that home in on a goal: each frame the mover turns a little towards it and goes on by its speed.
 *
 * Scratch holds the mover's number and twice the number. An angle is a byte: 0 right, $40 down, $80 left, $C0
 * up.
 */
#include "ct.h"

enum { NEAR = 0x10, QUARTER_TURN = 0x40 };

/* The mover's heading for this frame: turned towards the goal's by up to so many steps, one way or the other.
   Once it has met the goal's angle it follows that from then on. */
static u8 turn_to_goal(u16 mover, u16 steps, u32 locked, u32 heading, u32 left)
{
    u8 angle;
    u8 step;

    if (rd8(locked + mover) != 0) {
        return rd8(heading_angle);
    }
    angle = rd8(heading + mover);
    if (angle == rd8(heading_angle)) {
        return angle;
    }
    step = rd8(left + mover) == 0 ? 0x01 : 0xFF;
    angle = rd8(heading + mover);
    do {
        angle = (u8)(angle + step);
        if (angle == rd8(heading_angle)) {
            inc8(locked + mover);
            return angle;
        }
    } while (--steps != 0);
    return angle;
}

/*
 * @routine CF:F405 BattleGfxFigureHoming
 * WHAT IT DOES: Lets a figure run at a goal, turning towards it as it goes, and turns its picture the way it
 * heads.
 * HOW: Within 16 points of the goal it counts as arrived. The speed is also the number of angle steps it can
 * turn in a frame.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxFigureHoming(u16 a)
{
    u16 figure = rd16(mover_now);
    u16 at;
    u8 value;

    value = rd8(fighter_x + figure);
    wr8(mover_place, value);
    wr8(heading_from, value);
    value = rd8(fighter_y + figure);
    wr8(mover_place + 1, value);
    wr8(heading_from + 1, value);
    value = rd8(fighter_goal_x + figure);
    wr8(mover_goal, value);
    wr8(heading_goal, value);
    value = rd8(fighter_goal_y + figure);
    wr8(mover_goal + 1, value);
    wr8(heading_goal + 1, value);
    wr8(mover_near_limit, NEAR);
    BattleGfxIsNear();
    if (rd8(mover_near_goal) != 0) {
        inc8(fighter_motion_over + figure);
        return a;
    }

    a = BattleGfxHeadingTo();
    figure = rd16(mover_now);
    value = rd8(fighter_speed + figure);
    wr8(gfx_scratch_00, value);
    at = (u16)((a & 0xFF00) | value);
    value = turn_to_goal(figure, at, fighter_homing_straight, fighter_homing_angle, fighter_homing_left);
    wr8(fighter_homing_angle + figure, value);
    at = (u16)((a & 0xFF00) | value);
    value = rd8(facing_of_angle + at);
    figure = rd16(mover_now);
    wr8(fighter_facing + figure, value);

    a = BattleGfxPathSine((u16)((a & 0xFF00) | rd8(fighter_homing_angle + figure))).a;
    wr8(mover_place, LO(a));
    figure = rd16(mover_now);
    value = (u8)(rd8(fighter_homing_angle + figure) + QUARTER_TURN);
    a = BattleGfxPathSine((u16)((a & 0xFF00) | value)).a;
    wr8(mover_place + 1, LO(a));
    figure = rd16(mover_now);
    value = rd8(fighter_y + figure);
    wr8(fighter_y + figure, (u8)(value + rd8(mover_place)));
    value = rd8(fighter_x + figure);
    wr8(fighter_x + figure, (u8)(value + rd8(mover_place + 1)));
    return a;
}

/* An effect's place as a byte: one left of or above the screen counts as 0. */
static u8 place_on_screen(u16 *a, u32 low, u32 high)
{
    if (rd8(high) & 0x80) {
        *a = 0;
        return 0;
    }
    return rd8(low);
}

/*
 * @routine CF:F884 BattleGfxEffectHoming
 * WHAT IT DOES: Lets an effect sprite fly at a goal, turning towards it as it goes, and turns its picture the
 * way it heads.
 * HOW: The same as for a figure, with places that are words, so that it can come in from outside the screen.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
 * came or 0.
 */
u16 BattleGfxEffectHoming(u16 a)
{
    u16 effect = rd16(mover_now);
    u16 word = rd16(mover_word_offset);
    struct r_a16_n way;
    u16 at;
    u16 place;
    u8 value;

    value = place_on_screen(&a, sprite_x + word, sprite_x + 1 + word);
    wr8(mover_place, value);
    wr8(heading_from, value);
    value = place_on_screen(&a, sprite_y + word, sprite_y + 1 + word);
    wr8(mover_place + 1, value);
    wr8(heading_from + 1, value);
    value = rd8(sprite_goal_x + effect);
    wr8(mover_goal, value);
    wr8(heading_goal, value);
    value = rd8(sprite_goal_y + effect);
    wr8(mover_goal + 1, value);
    wr8(heading_goal + 1, value);
    wr8(mover_near_limit, NEAR);
    BattleGfxIsNear();
    if (rd8(mover_near_goal) != 0) {
        inc8(sprite_motion_over + effect);
        return a;
    }

    a = BattleGfxHeadingTo();
    effect = rd16(mover_now);
    value = rd8(sprite_speed + effect);
    wr8(gfx_scratch_00, value);
    at = (u16)((a & 0xFF00) | value);
    value = turn_to_goal(effect, at, sprite_homing_straight, sprite_homing_angle, sprite_homing_left);
    wr8(sprite_homing_angle + effect, value);
    at = (u16)((a & 0xFF00) | value);
    value = rd8(facing_of_angle + at);
    effect = rd16(mover_now);
    wr8(sprite_facing + effect, value);

    wr8(mover_long_offset + 1, 0);
    wr8(mover_place + 1, 0);
    way = BattleGfxPathSine((u16)((a & 0xFF00) | rd8(sprite_homing_angle + effect)));
    wr8(mover_long_offset, LO(way.a));
    if (way.n) {
        wr8(mover_long_offset + 1, 0xFF);
    }
    effect = rd16(mover_now);
    value = (u8)(rd8(sprite_homing_angle + effect) + QUARTER_TURN);
    way = BattleGfxPathSine((u16)((way.a & 0xFF00) | value));
    wr8(mover_place, LO(way.a));
    if (way.n) {
        wr8(mover_place + 1, 0xFF);
    }

    word = rd16(mover_word_offset);
    place = rd16(sprite_y + word);
    wr16(sprite_y + word, (u16)(place + rd16(mover_long_offset)));
    place = rd16(sprite_x + word);
    wr16(sprite_x + word, (u16)(place + rd16(mover_place)));
    return 0;
}
