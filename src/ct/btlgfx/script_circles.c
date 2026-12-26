/*
 * Battle animation scripts: the commands that send a figure round a point, on a circle or on
 * an ellipse half as high as it is wide.
 */
#include "ct.h"

/*
 * What the four commands hand on in the scratch bytes:
 *   80  how far from the middle (7 bits), and in the top bit which way round
 *   82  the angle to start at; $FF: the figure's own heading
 *   84  how far round, in quarter turns
 *   8E  how long the command is, 8F  which motion the frame work does (3 circle, 5 ellipse)
 * and the middle in the script's point. A full turn is 256.
 *
 * Script 0 to 3 move one fighter of the action, script 4 all the targets together, and
 * scripts 8 to 15 the effect sprites 0 to 7. `high` is the accumulator's upper half, which
 * the bytes read into the lower half leave alone and which is part of the indexes.
 */
enum {
    SCRIPT_TARGETS = 4, SCRIPT_SPRITES = 8,
    MOTION_CIRCLE = 3, MOTION_ELLIPSE = 5,
    OWN_HEADING = 0xFF, OTHER_WAY = 0x80, QUARTER_TURN = 0x40
};

/* The command's operand. */
static u8 operand(u16 y, u16 n)
{
    return rd8(rd24(anim_script_pointer) + (u16)(y + n));
}

/* The middle is the point the script remembered. */
static void middle_from_memory(void)
{
    wr8(script_point_x, rd8(script_memory_x));
    wr8(script_point_y, rd8(script_memory_y));
}

/* Operands 2 to 4, or 1 to 3 where the middle is not among them. */
static void read_course(u16 y, u16 n)
{
    wr8(gfx_work_1, operand(y, n));
    wr8(gfx_work_2, operand(y, (u16)(n + 1)));
    wr8(gfx_work_3, operand(y, (u16)(n + 2)));
}

/* The first angle and the step. The step is taken back once, as it is added before the
   figure is drawn. */
static void set_angles(u32 speed, u32 angle, u32 step)
{
    if (rd8(gfx_work_1) < OTHER_WAY) {
        u8 start = rd8(gfx_work_2);

        wr8(angle, (u8)(start - rd8(speed)));
        wr8(step, rd8(speed));
    } else {
        u8 start = rd8(gfx_work_2);

        wr8(angle, (u8)(start + rd8(speed)));
        wr8(step, (u8)-rd8(speed));
    }
}

/* The number of steps: the quarter turns times 64, by the speed. It goes to a table of words
   by the figure's number. Hands back the accumulator's upper half. */
static u16 count_steps(u32 speed, u32 table, u16 figure)
{
    u16 high, word;

    wr8(byte_factor_2, rd8(gfx_work_3));
    wr8(byte_factor_1, QUARTER_TURN);
    BattleGfxMultiply();
    wr16(dividend, rd16(byte_product));
    wr8(division_divisor, rd8(speed));
    high = BattleGfxDivide() & 0xFF00;
    word = high | (u8)(figure << 1);
    wr8(table + word, rd8(division_quotient));
    wr8(table + 1 + word, rd8(division_quotient + 1));
    return high;
}

/* Sets a fighter off. It stands in the middle from now on; how far it is from there is its
   shift. */
static u16 start_fighter(u16 who)
{
    u16 high;

    if (rd8(gfx_work_2) == OWN_HEADING) {
        wr8(gfx_work_2, rd8(fighter_heading + who));
    }
    {
        u8 middle = rd8(script_point_x);

        wr8(fighter_circle_x + who, middle);
        wr8(fighter_x + who, middle);
        middle = rd8(script_point_y);
        wr8(fighter_circle_y + who, middle);
        wr8(fighter_y + who, middle);
    }
    set_angles(fighter_speed + who, fighter_circle_angle + who, fighter_circle_turn + who);
    wr8(fighter_circle_radius + who, rd8(gfx_work_1) & 0x7F);
    wr8(fighter_step_countdown + who, 1);
    wr8(fighter_motion + who, rd8(script_command_mode));
    wr8(fighter_motion_over + who, 0);
    high = count_steps(fighter_speed + who, fighter_circle_steps, who);
    wr8(fighter_moving + who, 1);
    return high;
}

/* The same for an effect sprite. */
static u16 start_sprite(u16 sprite)
{
    u16 high;

    if (rd8(gfx_work_2) == OWN_HEADING) {
        wr8(gfx_work_2, rd8(sprite_heading + sprite));
    }
    wr8(sprite_circle_x + sprite, rd8(script_point_x));
    wr8(sprite_circle_y + sprite, rd8(script_point_y));
    set_angles(sprite_speed + sprite, sprite_circle_angle + sprite, sprite_circle_turn + sprite);
    wr8(sprite_circle_radius + sprite, rd8(gfx_work_1) & 0x7F);
    wr8(sprite_step_countdown + sprite, 1);
    wr8(sprite_motion + sprite, rd8(script_command_mode));
    wr8(sprite_motion_over + sprite, 0);
    high = count_steps(sprite_speed + sprite, sprite_circle_steps, sprite);
    wr8(sprite_moving + sprite, 1);
    return high;
}

/*
 * @routine C1:6CF3 BattleGfxScriptCirclePoint
 * WHAT IT DOES: Animation command: the figure goes round a point on a circle. Operands: which
 * point, distance and way round, first angle, how many quarter turns.
 * HOW: Reads the operands, has the point worked out and goes on with what the circle commands
 * share.
 * WAITS: no; the script stays on the command until the figure has been round.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptCirclePoint(u16 a, u16 y)
{
    u8 point;

    wr8(gfx_work_4, operand(y, 1));
    read_course(y, 2);
    point = rd8(gfx_work_4);
    a = BattleGfxScriptPoint(W(HI(a), point));
    wr8(gfx_work_11, 5);
    return BattleGfxScriptCircleMotion(a);
}

/*
 * @routine C1:6D10 BattleGfxScriptCircleMotion
 * WHAT IT DOES: The circle commands: the motion is a true circle.
 * HOW: Notes the kind of motion and goes on with what the circle and ellipse commands share.
 * WAITS: no.
 * Entry: a, its high byte is handed on. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptCircleMotion(u16 a)
{
    wr8(script_command_mode, MOTION_CIRCLE);
    return BattleGfxScriptGoRound(a);
}

/*
 * @routine C1:6D14 BattleGfxScriptGoRound
 * WHAT IT DOES: The circle and ellipse commands: starts the figure off, and after that waits
 * until it has been round.
 * HOW: The first angle, the step (the figure's speed, taken as an angle) and the number of
 * steps are worked out; the frame work does the rest and says when it is over. For the
 * targets together it is counted, the frame after the start, how many have finished, and the
 * script goes on when that is none: so in practice it goes on in the second frame, while they
 * are still going round. The count is the wrong way about in the original.
 * WAITS: no; the script itself stays on the command until the figure has been round.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptGoRound(u16 a)
{
    u16 high = a & 0xFF00;
    bool over = false;
    u8 slot = rd8(anim_script_slot);

    if (slot >= SCRIPT_SPRITES) {
        u16 sprite = rd16(script_sprite);

        if (rd8(sprite_moving + sprite) == 0) {
            high = start_sprite(sprite);
        } else {
            sprite = rd16(script_sprite);
            if (rd8(sprite_motion_over + sprite) != 0) {
                wr8(sprite_moving + sprite, 0);
                over = true;
            }
        }
    } else if (slot != SCRIPT_TARGETS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        if (rd8(fighter_moving + who) == 0) {
            high = start_fighter(who);
        } else if (rd8(fighter_motion_over + who) != 0) {
            high = 0;
            wr8(fighter_moving + who, 0);
            over = true;
        }
    } else {
        bool under_way = false;
        u8 listed;

        high = 0;
        wr16(gfx_work_4, 0);
        for (;;) {
            u16 who;

            listed = rd8(action_targets + rd16(gfx_work_4));
            if (listed >= 0x80) {
                break;
            }
            who = high | listed;
            if (rd8(fighter_moving + who) != 0) {
                under_way = true;
                break;
            }
            high = start_fighter(who);
            inc8(gfx_work_4);
        }
        if (under_way) {
            high = 0;
            wr16(gfx_work_4, 0);
            wr8(gfx_work_3, 0);
            while ((listed = rd8(action_targets + rd16(gfx_work_4))) < 0x80) {
                if (rd8(fighter_motion_over + listed) != 0) {
                    wr8(fighter_moving + listed, 0);
                    inc8(gfx_work_3);
                }
                inc8(gfx_work_4);
            }
            over = rd8(gfx_work_3) == 0;
        }
    }
    return BattleGfxScriptAdvance(high | (over ? rd8(gfx_work_11) : 0));
}

/*
 * @routine C1:6F31 BattleGfxScriptCircleMemory
 * WHAT IT DOES: Animation command: the figure goes round the remembered point on a circle.
 * Operands: distance and way round, first angle, how many quarter turns.
 * HOW: Reads the operands and goes on with what the circle commands share.
 * WAITS: no; the script stays on the command until the figure has been round.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptCircleMemory(u16 a, u16 y)
{
    read_course(y, 1);
    middle_from_memory();
    wr8(gfx_work_11, 4);
    return BattleGfxScriptCircleMotion(a);
}

/*
 * @routine C1:6F53 BattleGfxScriptEllipsePoint
 * WHAT IT DOES: Animation command: the figure goes round a point on an ellipse. Operands:
 * which point, distance and way round, first angle, how many quarter turns.
 * HOW: Reads the operands, has the point worked out and goes on with what the circle and
 * ellipse commands share.
 * WAITS: no; the script stays on the command until the figure has been round.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptEllipsePoint(u16 a, u16 y)
{
    u8 point;

    wr8(gfx_work_4, operand(y, 1));
    read_course(y, 2);
    point = rd8(gfx_work_4);
    a = BattleGfxScriptPoint(W(HI(a), point));
    wr8(gfx_work_11, 5);
    wr8(script_command_mode, MOTION_ELLIPSE);
    return BattleGfxScriptGoRound(a);
}

/*
 * @routine C1:6F75 BattleGfxScriptEllipseMemory
 * WHAT IT DOES: Animation command: the figure goes round the remembered point on an ellipse.
 * Operands: distance and way round, first angle, how many quarter turns.
 * HOW: Reads the operands and goes on with what the circle and ellipse commands share.
 * WAITS: no; the script stays on the command until the figure has been round.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptEllipseMemory(u16 a, u16 y)
{
    read_course(y, 1);
    middle_from_memory();
    wr8(gfx_work_11, 4);
    wr8(script_command_mode, MOTION_ELLIPSE);
    return BattleGfxScriptGoRound(a);
}
