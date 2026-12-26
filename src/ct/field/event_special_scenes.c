/* Event commands that leave the field for a scene of its own, and those that open, change and close
   shapes drawn over the field with the screen's windows. */
#include "ct.h"

/* The effects that run by themselves while the script goes on. The number is the one the frame loop goes
   by. */
enum {
    EFFECT_NONE = 0,
    EFFECT_LIGHT_GROWS = 1,
    EFFECT_LIGHT_SHRINKS = 2,
    EFFECT_GATE = 3,
    EFFECT_TINT_GROWS = 4,
    EFFECT_TINT_SHRINKS = 5,
    EFFECT_POLYGON = 6,
    EFFECT_7 = 7,
    EFFECT_9 = 9,
    EFFECT_11 = 11,
    EFFECT_12 = 12,
    EFFECT_12_DONE = 13,
    EFFECT_END_TINT = 14
};

/* What a gate does: one of two movements, or 0 when that is over. */
enum { GATE_DONE = 0, GATE_MOVEMENT_1 = 1, GATE_MOVEMENT_2 = 2 };
enum { GATE_WORK_AREA = 0x17C8, GATE_WORK_BANK = 0x7F };

enum {
    POLYGON_VALUES = 8,         /* four corners of a shape at the start and at the end */
    FIRST_SUBCOMMAND = 0x90,    /* in command $FF: smaller numbers are scenes */
    TOP_BIT = 0x80
};

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

/*
 * One value's step per frame, in 256ths, on its way to the goal: the way divided by the number of frames.
 * The divider works without signs, so a way back is turned round before and after.
 */
static u16 step_per_frame(u16 goal, u16 from)
{
    bool forward = goal >= from;
    u16 way = forward ? (u16)(goal - from) : (u16)(from - goal);
    u16 step;

    if (way == 0) {
        return 0;
    }
    wr16(WRDIVL, way);
    wr8(WRDIVB, rd8(direction_index_or_shape_frames));
    step = rd16(RDDIVL);
    return forward ? step : (u16)(0 - step);
}

/*
 * @routine C0:3F26 EventDrawPolygon
 * WHAT IT DOES: Event command $FE: draws a shape with straight edges over the screen that changes into
 * another one over a number of frames, such as the light of a door that opens.
 * HOW: Eight pairs of bytes follow the number of frames: a value at the start and at the end. For each
 * the start, in 256ths, and the step per frame are put into the list the effect works with. The high byte
 * of the start comes from the script; its low byte is always 0.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventDrawPolygon(u16 y)
{
    u8 frames = operand(y, 1);

    wr8(direction_index_or_shape_frames, frames);
    wr8(corners_frames_left, frames);
    wr16(script_position_kept, (u16)(y + 2));
    wr8(way_from_column, 0);
    wr8(direction_distance_1_or_shape_place, 0);
    wr8(direction_distance_2, 0);
    wr8(direction_or_pose_wanted, POLYGON_VALUES);
    do {
        u16 at = rd16(script_position_kept);
        u8 goal;
        u16 step, entry;

        wr8(way_from_row, operand(at, 0));
        goal = operand(at, 1);
        wr16(script_position_kept, (u16)(at + 2));
        step = step_per_frame(W(goal, 0), rd16(way_from_column));
        entry = rd16(direction_distance_1_or_shape_place);
        wr16(corner_speeds + entry, step);
        wr16(corner_places + entry, rd16(way_from_column));
        wr16(direction_distance_1_or_shape_place, (u16)(entry + 2));
    } while (dec8(direction_or_pose_wanted) != 0);
    wr8(screen_effect, EFFECT_POLYGON);
    return (struct r_x16_c){ rd16(script_position_kept), false };
}

/*
 * @routine C0:3FAF EventSpecialScene
 * WHAT IT DOES: Event command $FF: leaves the field for one of the game's special scenes, or does one of
 * 20 further commands that work on the field itself.
 * HOW: A second byte from $90 on is a further command, found through a table. With a smaller one the
 * picture fades to black, the field going on meanwhile, the screen's transfers are switched off, and the
 * scene program, or for $80 to $8F one of four other programs, takes over with a fresh stack.
 * WAITS: for the frames of the fade.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it, carry clear;
 * none for a scene.
 */
struct r_x16_y8_c EventSpecialScene(u16 y)
{
    struct r_x16_y8 next;
    u8 number = operand(y, 1);
    u8 brightness;

    wr8(field_scratch_df, number);
    if (number >= FIRST_SUBCOMMAND) {
        u8 index = (u8)((u8)(rd8(field_scratch_df) - FIRST_SUBCOMMAND) << 1);

        next = EventSpecialCommand(index, index, index, y);
        return (struct r_x16_y8_c){ next.x, next.y, false };
    }

    brightness = rd8(field_brightness);
    if (brightness != 0 && !(brightness & TOP_BIT)) {
        do {
            dec8(field_brightness);
            MapWalkAndScroll();
            (void)FieldMoveColoursEntry();
            FieldWaitForBlank();
            brightness = rd8(field_brightness);
        } while (!((u8)(brightness - 1) & TOP_BIT));
    }
    FieldDarkenScreen();
    number = rd8(field_scratch_df);
    if (!(number & TOP_BIT)) {
        SystemSceneStartEntry(number);
    } else if (number == 0x80) {
        FieldTunnelLongEntry();
    } else if (number == 0x81) {
        FieldTunnelMiddleEntry();
    } else if (number == 0x82) {
        FieldTunnelShortEntry();
    } else {
        FieldTunnelFlickeringEntry();
    }
    return (struct r_x16_y8_c){ y, (u8)y, false };
}

/* A shape that grows: its middle and how far it grows, from nothing. */
static u16 start_growing(u16 command, u8 effect)
{
    wr8(effect_circle_x, operand(command, 2));
    wr8(effect_circle_y, operand(command, 3));
    wr8(effect_circle_last_radius, operand(command, 4));
    wr8(window_shape_step, 0);
    wr8(screen_effect, effect);
    return (u16)(command + 5);
}

/*
 * @routine C0:4036 EventLightGrows
 * WHAT IT DOES: Event command $FF $90: a bright shape grows over the screen.
 * HOW: Keeps the two coordinates and the size to reach, and starts the effect; the frame loop does the
 * rest.
 * WAITS: no.
 * Entry: y = the command. Exit: the next command.
 */
u16 EventLightGrows(u16 y)
{
    return start_growing(y, EFFECT_LIGHT_GROWS);
}

/*
 * @routine C0:4055 EventLightShrinks
 * WHAT IT DOES: Event command $FF $91: the bright shape shrinks away again.
 * HOW: Starts the effect that goes back from the size reached.
 * WAITS: no.
 * Entry: y = the command. Exit: the next command.
 */
u16 EventLightShrinks(u16 y)
{
    wr8(screen_effect, EFFECT_LIGHT_SHRINKS);
    return (u16)(y + 2);
}

/*
 * The four commands for a gate share this: start it if nothing else is running, else look whether it is
 * done. Hands back true once, when it is.
 */
static bool gate_is_done(u8 movement, u8 form)
{
    u8 effect = rd8(screen_effect);

    if (effect == EFFECT_NONE) {
        if (rd8(window_shape_work_50) == GATE_DONE) {
            wr8(window_shape_work_51, 0);
            wr8(window_shape_work_50, movement);
            wr16(window_shape_work_52, GATE_WORK_AREA);
            wr8(window_shape_work_54, GATE_WORK_BANK);
            wr8(screen_effect, EFFECT_GATE);
            wr8(window_shape_step, form);
        }
        return false;
    }
    return effect == EFFECT_GATE && rd8(window_shape_work_50) == GATE_DONE;
}

/* The gate is gone: the windows and the colour mixing go back to normal. */
static void remove_gate(void)
{
    wr8(screen_effect, EFFECT_NONE);
    wr8(lines_map_layers + 2, 0);
    wr8(lines_map_layers + 3, 0);
    wr8(window_setting_bg12, 0);
    wr8(window_setting_bg34, 0);
    wr8(window_setting_sprites, 0);
    wr8(second_window_right, 0);
    clear8(line_effect_channels, 0x80);
}

/* The picture stays black after a gate that swallows it. */
static void leave_dark(void)
{
    wr8(field_brightness, 0);
    wr8(screen_effect, EFFECT_NONE);
}

/*
 * @routine C0:405D EventGateFirst
 * WHAT IT DOES: Event command $FF $92: shows the first movement of a time gate and takes it away when it
 * is over.
 * HOW: Starts the gate with movement 1 in form 0, reads the command again each frame, and clears what the
 * gate used on the screen at the end.
 * WAITS: for the gate, by stopping the script for the frame.
 * Entry: y = the command. Exit: this command again or the next one.
 */
u16 EventGateFirst(u16 y)
{
    if (!gate_is_done(GATE_MOVEMENT_1, 0)) {
        return y;
    }
    remove_gate();
    return (u16)(y + 2);
}

/*
 * @routine C0:40B3 EventGateFirstToBlack
 * WHAT IT DOES: Event command $FF $94: shows the first movement of a time gate and leaves the screen dark
 * after it.
 * HOW: Starts the gate with movement 1 in form 3 and reads the command again each frame.
 * WAITS: for the gate, by stopping the script for the frame.
 * Entry: y = the command. Exit: this command again or the next one.
 */
u16 EventGateFirstToBlack(u16 y)
{
    if (!gate_is_done(GATE_MOVEMENT_1, 3)) {
        return y;
    }
    leave_dark();
    return (u16)(y + 2);
}

/*
 * @routine C0:40EF EventGateSecond
 * WHAT IT DOES: Event command $FF $93: shows the second movement of a time gate and takes it away when it
 * is over.
 * HOW: Starts the gate with movement 2 in form 1, reads the command again each frame, and clears what the
 * gate used on the screen at the end.
 * WAITS: for the gate, by stopping the script for the frame.
 * Entry: y = the command. Exit: this command again or the next one.
 */
u16 EventGateSecond(u16 y)
{
    if (!gate_is_done(GATE_MOVEMENT_2, 1)) {
        return y;
    }
    remove_gate();
    return (u16)(y + 2);
}

/*
 * @routine C0:4145 EventGateSecondToBlack
 * WHAT IT DOES: Event command $FF $95: shows the second movement of a time gate and leaves the screen
 * dark after it.
 * HOW: Starts the gate with movement 2 in form 2 and reads the command again each frame.
 * WAITS: for the gate, by stopping the script for the frame.
 * Entry: y = the command. Exit: this command again or the next one.
 */
u16 EventGateSecondToBlack(u16 y)
{
    if (!gate_is_done(GATE_MOVEMENT_2, 2)) {
        return y;
    }
    leave_dark();
    return (u16)(y + 2);
}

/*
 * @routine C0:4181 EventRestartGame
 * WHAT IT DOES: Event command $FF $96: starts the whole game over, as after switching on.
 * HOW: Waits for the vertical blank, switches the screen's transfers off, and goes to the start-up
 * program with a fresh stack.
 * WAITS: for the vertical blank.
 * Entry: y goes on. Exit: none.
 */
void EventRestartGame(u8 y)
{
    while (!(rd8(RDNMI) & 0x80)) {
    }
    FieldDarkenScreen();
    SystemPowerOnRegisters(y);
}

/*
 * @routine C0:4191 EventTintGrows
 * WHAT IT DOES: Event command $FF $97: a coloured shape grows over the screen.
 * HOW: The same as for the bright shape, with another effect.
 * WAITS: no.
 * Entry: y = the command. Exit: the next command.
 */
u16 EventTintGrows(u16 y)
{
    return start_growing(y, EFFECT_TINT_GROWS);
}

/*
 * @routine C0:41B0 EventTintShrinks
 * WHAT IT DOES: Event command $FF $98: the coloured shape shrinks away again.
 * HOW: Starts the effect that goes back from the size reached.
 * WAITS: no.
 * Entry: y = the command. Exit: the next command.
 */
u16 EventTintShrinks(u16 y)
{
    return EventStartEffect(EFFECT_TINT_SHRINKS, y);
}

/*
 * @routine C0:41B4 EventStartEffect7
 * WHAT IT DOES: Event command $FF $99: starts the screen effect number 7.
 * HOW: The common part with the number.
 * WAITS: no.
 * Entry: y = the command. Exit: the next command.
 */
u16 EventStartEffect7(u16 y)
{
    return EventStartEffect(EFFECT_7, y);
}

/*
 * @routine C0:41B8 EventStartEffect9
 * WHAT IT DOES: Event command $FF $9A: starts the screen effect number 9.
 * HOW: The common part with the number.
 * WAITS: no.
 * Entry: y = the command. Exit: the next command.
 */
u16 EventStartEffect9(u16 y)
{
    return EventStartEffect(EFFECT_9, y);
}

/*
 * @routine C0:41BA EventStartEffect
 * WHAT IT DOES: Starts a screen effect; the common part of five commands.
 * HOW: The frame loop goes by the number that is set here.
 * WAITS: no.
 * Entry: a = the effect, y = the command. Exit: the next command.
 */
u16 EventStartEffect(u8 a, u16 y)
{
    wr8(screen_effect, a);
    return (u16)(y + 2);
}

/*
 * @routine C0:41C0 EventStartEffect11
 * WHAT IT DOES: Event command $FF $9B: starts the screen effect number 11.
 * HOW: The common part with the number.
 * WAITS: no.
 * Entry: y = the command. Exit: the next command.
 */
u16 EventStartEffect11(u16 y)
{
    return EventStartEffect(EFFECT_11, y);
}

/*
 * @routine C0:41C4 EventEndTint
 * WHAT IT DOES: Event command $FF $9C: takes the coloured shape and the colour mixed into the screen away
 * at once.
 * HOW: Starts the effect that is only the end of the shrinking one.
 * WAITS: no.
 * Entry: y = the command. Exit: the next command.
 */
u16 EventEndTint(u16 y)
{
    return EventStartEffect(EFFECT_END_TINT, y);
}

/*
 * @routine C0:41C8 EventRunEffect12
 * WHAT IT DOES: Event command $FF $9E: starts the screen effect number 12 and waits until it is over.
 * HOW: Waits first for any other effect to end. The effect sets the number 13 when it is done, which also
 * is what the command leaves behind.
 * WAITS: for the effect, by stopping the script for the frame.
 * Entry: y = the command. Exit: this command again or the next one.
 */
u16 EventRunEffect12(u16 y)
{
    u8 effect = rd8(screen_effect);

    if (effect == EFFECT_NONE) {
        wr8(screen_effect, EFFECT_12);
    } else if (effect == EFFECT_12_DONE) {
        y = (u16)(y + 2);
    }
    return y;
}

/*
 * @routine C0:41DC EventAllowPush
 * WHAT IT DOES: Event command $FF $9D: says that the push of an object is over, so that the next can
 * begin.
 * HOW: Clears the flag that is set while an object is pushed aside; the game's own script for the push
 * ends with this.
 * WAITS: no.
 * Entry: y = the command. Exit: the next command.
 */
u16 EventAllowPush(u16 y)
{
    clear8(field_state_switches, 0x02);
    return (u16)(y + 2);
}
