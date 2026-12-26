/* The background of the Epoch's dial: a mode 7 picture whose matrix changes from line to line and flows. */
#include "ct.h"

enum { WORK_BANK = 0x7E, LINES = 0xE0, SECOND_LISTS_SHOWN = 0x0002, ANGLE_A_LINE = 4, QUARTER_APART = 0x80 };

/* Two pairs of lists, a word a line. One pair is shown while the other is written. */
enum { SCALE_ONE = 0x9176, SCALE_TWO = 0x9416, SHEAR_ONE = 0x9796, SHEAR_TWO = 0x9A36 };

/*
 * @routine C2:6F85 WorldEpochRipple
 * WHAT IT DOES: The object that lets the dial's background flow, once a frame.
 * HOW: Its state picks one of two routines: start, and move on.
 * WAITS: no.
 * Entry: X, the object. Exit: carry as that routine leaves it, always clear.
 */
bool WorldEpochRipple(u16 object)
{
    return WorldEpochRippleState((u8)(rd8(world_object_state + object) << 1));
}

/* Both banks of a line channel: that of its table and that of the lists the table points to. */
static void set_channel_banks(u32 bank, u32 data_bank)
{
    wr8(bank, WORK_BANK);
    wr8(data_bank, WORK_BANK);
}

/*
 * @routine C2:6F92 WorldEpochRippleStart
 * WHAT IT DOES: Fills the first lists for the flowing background and starts the four channels that send them.
 * HOW: Channels 2 and 5 write the matrix's two scales, 3 and 4 its two shears, a word each a line. The
 * angle grows by 4 a line; the scale is its cosine, the shear the sine an eighth of a turn
 * further on. The angle reached is kept for the next lines.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldEpochRippleStart(void)
{
    u16 object = rd16(world_current_object);
    u16 at, value;

    inc8(world_object_state + object);
    wr8(world_object_y + object, 0);
    wr8(world_trail_try + object, 0);
    wr8(world_channel_2_upper_lines, 0xF0);
    wr8(world_channel_3_upper_lines, 0xF0);
    wr8(world_channel_2_lower_lines, 0xF0);
    wr8(world_channel_3_lower_lines, 0xF0);
    wr8(world_channel_2_end, 0);
    wr8(world_channel_3_end, 0);
    wr16(DMAP2, 0x1B42);
    wr16(DMAP5, 0x1E42);
    wr16(A1T2L, 0x8A42);
    wr16(A1T5L, 0x8A42);
    set_channel_banks(A1B2, DASB2);
    set_channel_banks(A1B5, DASB5);
    wr16(DMAP3, 0x1C42);
    wr16(DMAP4, 0x1D42);
    wr16(A1T3L, 0x8A4F);
    wr16(A1T4L, 0x8A4F);
    set_channel_banks(A1B3, DASB3);
    set_channel_banks(A1B4, DASB4);
    set8(world_line_channels, 0x3C);
    clear8(world_line_lists_shown, 0x02);
    wr16(world_lines_upper_2, SCALE_ONE);
    wr16(world_lines_lower_2, SCALE_ONE + LINES);
    wr16(world_object_tiles, SCALE_ONE);
    clear8(world_line_lists_shown, 0x04);
    wr16(world_lines_upper_3, SHEAR_ONE);
    wr16(world_lines_lower_3, SHEAR_ONE + LINES);
    wr16(world_tile_kinds_pointer, SHEAR_ONE);

    object = rd16(world_current_object);
    wr16(world_look_x, rd16(world_object_y + object));
    wr16(world_argument_1, LINES);
    do {
        value = WorldCosineFine(rd16(world_look_x));
        at = rd16(world_object_tiles);
        wr16(world_argument_1 + at, value);
        wr16(world_object_tiles, (u16)(at + 2));
        value = WorldSineFine((u16)(rd16(world_look_x) + QUARTER_APART)).a;
        at = rd16(world_tile_kinds_pointer);
        wr16(world_argument_1 + at, value);
        wr16(world_tile_kinds_pointer, (u16)(at + 2));
        wr16(world_look_x, (u16)(rd16(world_look_x) + ANGLE_A_LINE));
    } while (dec16(world_argument_1) != 0);
    object = rd16(world_current_object);
    wr16(world_object_y + object, rd16(world_look_x));
    return false;
}

/* Shows one pair of lists and fills it with the other pair, moved up by a line. */
static void take_lists(u16 scale, u16 shear, u16 old_scale, u16 old_shear)
{
    wr16(world_lines_upper_2, scale);
    wr16(world_lines_lower_2, (u16)(scale + LINES));
    wr16(world_lines_upper_3, shear);
    wr16(world_lines_lower_3, (u16)(shear + LINES));
    move_up(AT(WORK_BANK, scale), AT(WORK_BANK, old_scale + 2), 0x1BF);
    move_up(AT(WORK_BANK, shear), AT(WORK_BANK, old_shear + 2), 0x1BF);
    wr16(world_object_tiles, scale);
    wr16(world_tile_kinds_pointer, shear);
}

/*
 * @routine C2:7087 WorldEpochRippleFlow
 * WHAT IT DOES: Moves the flowing background up by a line.
 * HOW: The pair of lists that is not shown takes the other one a line further on and gets one
 * new line at the bottom, for the next angle; the next vertical blank shows it.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldEpochRippleFlow(void)
{
    u16 object, value;

    if ((rd16(world_line_lists_shown) & SECOND_LISTS_SHOWN) == 0) {
        set16(world_line_lists_shown, SECOND_LISTS_SHOWN);
        take_lists(SCALE_TWO, SHEAR_TWO, SCALE_ONE, SHEAR_ONE);
    } else {
        clear16(world_line_lists_shown, SECOND_LISTS_SHOWN);
        take_lists(SCALE_ONE, SHEAR_ONE, SCALE_TWO, SHEAR_TWO);
    }
    object = rd16(world_current_object);
    value = WorldCosineFine(rd16(world_object_y + object));
    wr16(world_line_list_last + rd16(world_object_tiles), value);
    value = WorldSineFine((u16)(rd16(world_object_y + object) + QUARTER_APART)).a;
    wr16(world_line_list_last + rd16(world_tile_kinds_pointer), value);
    wr16(world_object_y + object, (u16)(rd16(world_object_y + object) + ANGLE_A_LINE));
    return false;
}
