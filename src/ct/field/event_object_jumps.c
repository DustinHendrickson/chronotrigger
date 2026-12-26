/* Event commands that move an object in one go: jumps, and steps in a direction for a number of frames. */
#include "ct.h"

enum { NOT_CHECKED = 0x80 };    /* the ground and other objects do not stop the movement */

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

/* The command is read again in the next frame. */
static struct r_x16_y8_c wait_here(u16 command)
{
    return (struct r_x16_y8_c){ command, (u8)command, false };
}

static u8 size_of(u8 speed)
{
    return (speed & 0x80) ? (u8)(0 - speed) : speed;
}

/*
 * The object is in the air for so many frames. The upward speed to begin with is half of what the fall
 * takes away again in that time; it is subtracted from the speed down the map.
 */
static void take_off(u16 object, u8 frames)
{
    u8 fall;
    u16 lift, down;

    wr8(object_steps_left + object, frames);
    wr8(WRMPYA, frames);
    fall = rd8(field_scratch_c1);
    wr8(WRMPYB, fall);
    wr8(object_fall + object, fall);
    lift = rd16(RDMPYL) >> 1;
    down = rd16(object_step_y + object);
    wr16(object_step_y + object, (u16)(down - lift));
}

/*
 * Works out how many frames the way takes at the object's speed and takes off. False if there is no way to
 * go in this direction, or no speed.
 */
static bool take_off_over(u16 object, u32 goal, u32 from, u32 speed_place)
{
    u8 to = rd8(goal);
    u8 start = rd8(from);
    u8 way = to >= start ? (u8)(to - start) : (u8)(start - to);
    u8 speed;

    if (way == 0) {
        return false;
    }
    wr16(WRDIVL, W(way, 0));
    speed = rd8(speed_place + object);
    if (speed == 0) {
        return false;
    }
    wr8(WRDIVB, size_of(speed));
    take_off(object, rd8(RDDIVL));
    return true;
}

/*
 * @routine C0:4D06 EventJumpToTile
 * WHAT IT DOES: Event command $7A: the object jumps to a tile, in an arc, and the script waits until it
 * has landed.
 * HOW: The direction to the tile gives the two speeds. The time in the air is the way across divided by
 * its speed, or the way down if there is none across; for a jump on the spot it is the command's last
 * byte. That byte is also how much the object falls more each frame, and half of what it falls in all is
 * the speed upwards at the start.
 * WAITS: for the landing, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventJumpToTile(u16 y)
{
    u16 object = rd16(current_object);

    if (rd8(object_command_under_way + object) != 0) {
        if (rd8(object_steps_left + object) != 0) {
            return (struct r_x16_c){ y, false };
        }
        wr8(object_command_under_way + object, 0);
        wr8(object_jumps + object, 0);
        return (struct r_x16_c){ (u16)(y + 4), true };
    }
    wr16(script_position_kept, y);
    wr8(way_to_column, operand(y, 1));
    wr8(way_to_row, operand(y, 2));
    wr8(field_scratch_c1, operand(y, 3));
    object = rd16(current_object);
    wr8(way_from_column, rd8(object_map_column + object));
    wr8(way_from_row, rd8(object_map_row + object));
    ObjectDirectionTo();
    object = rd16(current_object);
    object = ObjectStepByDirection((u8)object);
    if (!take_off_over(object, way_to_column, way_from_column, object_step_x) &&
        !take_off_over(object, way_to_row, way_from_row, object_step_y)) {
        take_off(object, rd8(field_scratch_c1));
    }
    wr8(object_command_under_way + object, 1);
    wr8(object_jumps + object, 1);
    return (struct r_x16_c){ rd16(script_position_kept), false };
}

/*
 * @routine C0:4E25 EventJumpBySpeed
 * WHAT IT DOES: Event command $7B: the object jumps with the speeds the command gives, and the script
 * waits until the time is up.
 * HOW: The four bytes are the speed across, the speed down, how much it falls more each frame, and the
 * number of frames.
 * WAITS: for the landing, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte, or the object's when the jump begins.
 */
struct r_x16_y8_c EventJumpBySpeed(u16 y)
{
    u16 object = rd16(current_object);
    u8 value;

    if (rd8(object_command_under_way + object) != 0) {
        if (rd8(object_steps_left + object) != 0) {
            return wait_here(y);
        }
        wr8(object_command_under_way + object, 0);
        wr8(object_jumps + object, 0);
        return (struct r_x16_y8_c){ (u16)(y + 5), (u8)y, true };
    }
    wr16(script_position_kept, y);
    value = operand(y, 1);
    object = rd16(current_object);
    wr8(object_step_x + object, value);
    wr8(object_step_y + object, operand(y, 2));
    wr8(object_fall + object, operand(y, 3));
    wr8(object_steps_left + object, operand(y, 4));
    wr8(object_command_under_way + object, 1);
    wr8(object_jumps + object, 1);
    return (struct r_x16_y8_c){ rd16(script_position_kept), (u8)object, false };
}

/*
 * @routine C0:4E73 EventMoveInDirection
 * WHAT IT DOES: Event command $92: the object walks in a direction for a number of frames, facing that
 * way.
 * HOW: The direction is one of 256, and a table makes the side to face out of it. Nothing stops the walk.
 * The animation is chosen by the speed, and the object stands when it has arrived.
 * WAITS: for the walk, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventMoveInDirection(u16 y)
{
    u16 object = rd16(current_object);
    u8 value, last_y;

    if (rd8(object_command_under_way + object) != 0) {
        if (rd8(object_steps_left + object) != 0) {
            return wait_here(y);
        }
        wr8(object_command_under_way + object, 0);
        ObjectAnimateStand();
        return (struct r_x16_y8_c){ (u16)(y + 3), (u8)y, true };
    }
    value = operand(y, 1);
    wr16(direction_or_pose_wanted, value);
    value = rd8(facing_of_angle + value);
    object = rd16(current_object);
    wr8(object_facing + object, value);
    wr8(object_walk_state + object, NOT_CHECKED);
    value = operand(y, 2);
    object = rd16(current_object);
    wr8(object_steps_left + object, value);
    inc8(object_command_under_way + object);
    wr16(script_position_kept, y);
    last_y = ObjectStepOnGround((u8)object, (u8)y);
    ObjectAnimateWalk();
    return (struct r_x16_y8_c){ rd16(script_position_kept), last_y, false };
}

/* The walk of the next two commands is over, or still going on. */
static struct r_x16_y8_c end_slide(u16 command, u16 object)
{
    if (rd8(object_steps_left + object) != 0) {
        return wait_here(command);
    }
    wr8(object_command_under_way + object, 0);
    return (struct r_x16_y8_c){ (u16)(command + 3), (u8)command, true };
}

/* It begins: direction and frames are set. */
static struct r_x16_y8_c begin_slide(u16 command, u8 frames)
{
    u16 object = rd16(current_object);
    u8 last_y;

    wr8(object_steps_left + object, frames);
    wr8(object_walk_state + object, NOT_CHECKED);
    inc8(object_command_under_way + object);
    wr16(script_position_kept, command);
    last_y = ObjectStepOnGround((u8)object, (u8)command);
    return (struct r_x16_y8_c){ rd16(script_position_kept), last_y, false };
}

/*
 * @routine C0:4EC7 EventSlideInDirection
 * WHAT IT DOES: Event command $9C: the object moves in a direction for a number of frames, without
 * turning or walking.
 * HOW: Like $92, but side and animation stay as they are.
 * WAITS: for the movement, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventSlideInDirection(u16 y)
{
    u16 object = rd16(current_object);

    if (rd8(object_command_under_way + object) != 0) {
        return end_slide(y, object);
    }
    wr16(direction_or_pose_wanted, operand(y, 1));
    return begin_slide(y, operand(y, 2));
}

/*
 * @routine C0:4F0A EventSlideByVariables
 * WHAT IT DOES: Event command $9D: like $9C, with direction and time from two of the script's variables.
 * HOW: The command's bytes are the variables' numbers.
 * WAITS: for the movement, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
 * byte as the step leaves it.
 */
struct r_x16_y8_c EventSlideByVariables(u16 y)
{
    u16 object = rd16(current_object);
    u16 number, value;

    if (rd8(object_command_under_way + object) != 0) {
        return end_slide(y, object);
    }
    number = operand(y, 1);
    value = rd16(event_script_variables + (u16)(number * 2));
    wr16(direction_or_pose_wanted, value & 0x00FF);
    number = rd16(script_data + (u16)(y + 2)) & 0x00FF;
    return begin_slide(y, rd8(event_script_variables + (u16)(number * 2)));
}
