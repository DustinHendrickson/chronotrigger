/* Routines world scripts call for effects that differ from line to line:
   circles, swaying layers and noise. */
#include "ct.h"

enum { WORK_BANK = 0x7E, CHANNEL_1 = 0x02, CHANNEL_2 = 0x04 };

/* Where the two halves of a list begin, for the upper and the lower 112 lines. */
enum { LIST_A_ONE = 0x8B56, LIST_A_TWO = 0x8DF6, LIST_B_ONE = 0x9176, LIST_B_TWO = 0x9416, HALF_LIST = 0xE0 };

/* Channel 1 writes the pair of registers in `mode` line by line, from the list whose halves are noted. */
static void start_channel_1(u16 mode)
{
    wr8(world_channel_1_upper_lines, 0xF0);
    wr8(world_channel_1_lower_lines, 0xF0);
    wr8(world_channel_1_end, 0);
    wr16(DMAP1, mode);
    wr16(A1T1L, 0x8A35);
    wr8(A1B1, WORK_BANK);
    wr8(DASB1, WORK_BANK);
    set8(world_line_channels, CHANNEL_1);
}

/* The same with channel 2 and its own table. */
static void start_channel_2(u16 mode)
{
    wr8(world_channel_2_upper_lines, 0xF0);
    wr8(world_channel_2_lower_lines, 0xF0);
    wr8(world_channel_2_end, 0);
    wr16(DMAP2, mode);
    wr16(A1T2L, 0x8A42);
    wr8(A1B2, WORK_BANK);
    wr8(DASB2, WORK_BANK);
    set8(world_line_channels, CHANNEL_2);
}

/*
 * @routine C2:78E3 WorldCircleStart
 * WHAT IT DOES: Starts channel 1 for a circle cut out by the first window and draws it once. Nothing is
 * known to call it.
 * HOW: The channel writes the window's left and right edge in every line; the drawing is the
 * next routine's.
 * WAITS: no.
 * Entry: nothing. Exit: nothing anybody reads.
 */
void WorldCircleStart(void)
{
    start_channel_1(0x2641);
    wr8(world_object_member_or_tiles + rd16(world_current_object), 0);
    (void)WorldCircleDraw();
}

/* What the circle drawing takes: the middle, the radius and the list's place. */
static void note_circle(u16 object)
{
    wr8(window_shape_work_50, rd8(world_object_x + object));
    wr8(window_shape_work_52, rd8(world_object_y + object));
    wr8(window_shape_work_54, rd8(world_object_tiles_above + object));
}

/*
 * @routine C2:7911 WorldCircleDraw
 * WHAT IT DOES: Draws a circle round the running object into the edges of the first window.
 * HOW: Two lists take turns, by a count in the object; the one drawn now is shown from the next
 * vertical blank on. The middle is the object's place and the radius its first own byte.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, the lowest bit of the count before this frame.
 */
struct r_x16_c WorldCircleDraw(void)
{
    u16 object = rd16(world_current_object);
    bool second = rd8(world_object_member_or_tiles + object) & 1;
    u16 list = second ? LIST_A_TWO : LIST_A_ONE;

    wr16(world_lines_upper_1, list);
    wr16(round_window_table, list);
    wr16(world_lines_lower_1, (u16)(list + HALF_LIST));
    inc8(world_object_member_or_tiles + object);
    note_circle(object);
    wr8(round_window_bank, WORK_BANK);
    SystemCircleWindowEntry(0);
    return (struct r_x16_c){ object, second };
}

/*
 * @routine C2:7957 WorldSecondCircleStart
 * WHAT IT DOES: Starts channel 2 for a shape cut out by the second window.
 * HOW: The channel writes that window's left and right edge in every line.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSecondCircleStart(void)
{
    start_channel_2(0x2841);
}

/*
 * @routine C2:7981 WorldSecondCircleDraw
 * WHAT IT DOES: Draws a flattened circle round the running object into the edges of the second window.
 * HOW: As the first window's, with lists of its own and the drawing's other shape, half as high.
 * The list is shown only after it has been drawn.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry clear.
 */
struct r_x16_c WorldSecondCircleDraw(void)
{
    u16 object = rd16(world_current_object);
    u16 list, low;
    bool c = false;

    inc8(world_object_member_or_tiles + object);
    list = rd8(world_object_member_or_tiles + object) & 1 ? LIST_B_TWO : LIST_B_ONE;
    wr16(round_window_table, list);
    wr8(round_window_bank, WORK_BANK);
    note_circle(object);
    SystemCircleWindowEntry(1);
    object = rd16(world_current_object);
    list = rd16(round_window_table);
    wr16(world_lines_upper_2, list);
    low = add16(list, HALF_LIST, &c);
    wr16(world_lines_lower_2, low);
    return (struct r_x16_c){ object, c };
}

/*
 * @routine C2:7A56 WorldNoiseStart
 * WHAT IT DOES: Makes layers 1 and 2 jump sideways line by line, as if the picture were torn.
 * HOW: Channels 1 and 2 write the two layers' scrolls from the same table. The first list is
 * 448 bytes of the game's own program, taken as noise; the second is the plain scroll of layer 1.
 * WAITS: no.
 * Entry: nothing. Exit: X, the end of the second list.
 */
u16 WorldNoiseStart(void)
{
    wr8(world_channel_1_upper_lines, 0xF0);
    wr8(world_channel_1_lower_lines, 0xF0);
    wr8(world_channel_1_end, 0);
    wr16(DMAP1, 0x0D42);
    wr16(DMAP2, 0x0F42);
    wr16(A1T1L, 0x8A35);
    wr16(A1T2L, 0x8A35);
    wr8(A1B1, WORK_BANK);
    wr8(DASB1, WORK_BANK);
    wr8(A1B2, WORK_BANK);
    wr8(DASB2, WORK_BANK);
    set8(world_line_channels, CHANNEL_1 | CHANNEL_2);
    move_up(AT(WORK_BANK, LIST_A_ONE), 0xC00000, 0x1C0);
    wr16(world_line_list_1b, rd16(world_object_y_speed));
    move_up(AT(WORK_BANK, LIST_A_TWO + 2), AT(WORK_BANK, LIST_A_TWO), 0x1BF);
    return LIST_A_TWO + 0x1BF;
}

/* Moves a half's place 32 lines on, and from the list's end back to its start. */
static bool move_noise(u32 half)
{
    u16 place = (u16)(rd16(half) + 0x40);
    bool back = place >= LIST_A_ONE + 0x1C0;

    wr16(half, back ? LIST_A_ONE : place);
    return back;
}

/*
 * @routine C2:7AAF WorldNoiseMove
 * WHAT IT DOES: Makes the torn picture flicker: each half of the screen takes the noise 32 lines further on.
 * HOW: Both places in the list move by 64 bytes and go back to its start at the end.
 * WAITS: no.
 * Entry: nothing. Exit: carry set if the lower half went back to the start.
 */
bool WorldNoiseMove(void)
{
    (void)move_noise(world_lines_upper_1);
    return move_noise(world_lines_lower_1);
}

/*
 * @routine C2:7ADA WorldLinesShowFirst
 * WHAT IT DOES: Shows channel 1's first list: with the torn picture, the noise.
 * HOW: Notes both halves for the next vertical blank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldLinesShowFirst(void)
{
    wr16(world_lines_upper_1, LIST_A_ONE);
    wr16(world_lines_lower_1, LIST_A_ONE + HALF_LIST);
}

/*
 * @routine C2:7AEB WorldLinesShowSecond
 * WHAT IT DOES: Shows channel 1's second list: with the torn picture, the plain scroll.
 * HOW: Notes both halves for the next vertical blank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldLinesShowSecond(void)
{
    wr16(world_lines_upper_1, LIST_A_TWO);
    wr16(world_lines_lower_1, LIST_A_TWO + HALF_LIST);
}

/*
 * @routine C2:7C56 WorldSwayStart
 * WHAT IT DOES: Starts channel 1 for swaying layer 2 from side to side line by line.
 * HOW: The channel writes the layer's sideways scroll in every line. Both lists are cleared, which
 * sets the lines still, and the running object's count too.
 * WAITS: no.
 * Entry: nothing. Exit: X, the end of what was cleared.
 */
u16 WorldSwayStart(void)
{
    start_channel_1(0x0F42);
    wr8(world_object_foot_or_limit + rd16(world_current_object), 0);
    wr16(world_line_list_1a, 0);
    move_up(AT(WORK_BANK, LIST_A_ONE + 1), AT(WORK_BANK, LIST_A_ONE), 0x45F);
    return LIST_A_ONE + 0x45F;
}

/*
 * @routine C2:7C97 WorldHeaveStart
 * WHAT IT DOES: Starts channel 2 for moving layer 2 up and down line by line.
 * HOW: As for the swaying, with the layer's other scroll and lists of its own.
 * WAITS: no.
 * Entry: nothing. Exit: X, the end of what was cleared.
 */
u16 WorldHeaveStart(void)
{
    start_channel_2(0x1042);
    wr8(world_object_foot_or_limit + rd16(world_current_object), 0);
    wr16(world_line_lists_2, 0);
    move_up(AT(WORK_BANK, LIST_B_ONE + 1), AT(WORK_BANK, LIST_B_ONE), 0x45F);
    return LIST_B_ONE + 0x45F;
}

/* Shows one of two lists and fills it with the other, a line further on.
   The last line is left for the wave. */
static void take_other_list(u32 halves, u16 list, u16 other)
{
    wr16(halves, list);
    wr16(halves + 2, (u16)(list + HALF_LIST));
    move_up(AT(WORK_BANK, list), AT(WORK_BANK, other + 2), 0x1BE);
    wr16(world_object_tiles, (u16)(list + 0x1BE));
}

/* Writes the wave's next line at the list's end: a sine times the object's first own byte. */
static struct r_x16_c next_wave_line(void)
{
    u16 object = rd16(world_current_object);
    u16 angle = (u16)(rd16(world_object_member_or_tiles + object) + 0x10);
    struct r_a16_c sine;
    u16 swing;

    wr16(world_object_member_or_tiles + object, angle);
    sine = WorldSineFine(angle);
    swing = sine.a;
    if (sine.a & 0x8000) {
        swing = (u16)(~swing + 1);
    }
    wr8(WRMPYA, (u8)swing);
    wr8(WRMPYB, rd8(world_object_tiles_above + object));
    wr8(world_object_x_fraction, WORK_BANK);
    swing = rd8(RDMPYH);
    if (sine.a & 0x8000) {
        swing = (u16)(~swing + 1);
    }
    wr16(rd24(world_object_tiles), swing);
    return (struct r_x16_c){ sine.a, sine.c };
}

/*
 * @routine C2:7CD8 WorldSwayMove
 * WHAT IT DOES: Lets the sideways wave through layer 2 run up the screen by a line.
 * HOW: Two lists take turns, by a count in the object. The one not shown takes the other a line further
 * on and gets a new last line: the next step of a sine, as wide as the object says.
 * WAITS: no.
 * Entry: nothing. Exit: X, the sine; carry set in the half circle where it is negative.
 */
struct r_x16_c WorldSwayMove(void)
{
    u16 object = rd16(world_current_object);

    inc8(world_object_foot_or_limit + object);
    if ((rd8(world_object_foot_or_limit + object) & 1) == 0) {
        take_other_list(world_lines_upper_1, LIST_A_ONE, LIST_A_TWO);
    } else {
        take_other_list(world_lines_upper_1, LIST_A_TWO, LIST_A_ONE);
    }
    return next_wave_line();
}

/*
 * @routine C2:7D5E WorldHeaveMove
 * WHAT IT DOES: Lets the up and down wave through layer 2 run up the screen by a line.
 * HOW: The same with channel 2's lists.
 * WAITS: no.
 * Entry: nothing. Exit: X, the sine; carry set in the half circle where it is negative.
 */
struct r_x16_c WorldHeaveMove(void)
{
    u16 object = rd16(world_current_object);

    inc8(world_object_foot_or_limit + object);
    if ((rd8(world_object_foot_or_limit + object) & 1) == 0) {
        take_other_list(world_lines_upper_2, LIST_B_ONE, LIST_B_TWO);
    } else {
        take_other_list(world_lines_upper_2, LIST_B_TWO, LIST_B_ONE);
    }
    return next_wave_line();
}
