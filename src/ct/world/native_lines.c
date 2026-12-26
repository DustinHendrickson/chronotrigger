/* Far routines world scripts call to start and fill tables that change the picture line by line:
   window edges, the fixed colour, and one layer's scroll. */
#include "ct.h"

enum { WORK_BANK = 0x7E, CHANNEL_1 = 0x02, CHANNEL_2 = 0x04, CHANNEL_3 = 0x08 };

/* What a channel writes: a register in the high byte, the way of writing in the low one. */
enum {
    WINDOW_1_EDGES = 0x2641,
    WINDOW_1_RIGHT = 0x2740,
    WINDOW_2_EDGES = 0x2841,
    FIXED_COLOUR = 0x3240,
    LAYER_1_DOWN = 0x0E42
};

enum { HALF_SCREEN = 0x70, HALF_WORDS = 0xE0, NO_LIGHT = 0xE0, FULL_LIGHT = 0xFF };
enum { LIGHT_LIST = 0x9176, LIGHT_LOWER = 0x91E6 };

/* Channel 1 writes line by line from the list whose two halves are noted at $7E:8A21. */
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

/* The same with channel 2 and the halves noted at $7E:8A25. */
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
 * @routine C6:E000 WorldStartWindow1
 * WHAT IT DOES: Starts channel 1 for a shape cut out by the first window.
 * HOW: The channel writes the window's left and right edge in every line. The same code stands
 * in the game three times, for scripts of their own each.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldStartWindow1(void)
{
    start_channel_1(WINDOW_1_EDGES);
}

/*
 * @routine C6:E318 WorldStartWindow1Again
 * WHAT IT DOES: Starts channel 1 for a shape cut out by the first window.
 * HOW: The second copy of the same code.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldStartWindow1Again(void)
{
    start_channel_1(WINDOW_1_EDGES);
}

/*
 * @routine C6:E448 WorldStartWindow1ForPill
 * WHAT IT DOES: Starts channel 1 for a shape cut out by the first window.
 * HOW: The third copy of the same code, next to the routines that draw a circle pulled long.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldStartWindow1ForPill(void)
{
    start_channel_1(WINDOW_1_EDGES);
}

/*
 * @routine C6:E340 WorldStartWindow2
 * WHAT IT DOES: Starts channel 2 for a shape cut out by the second window.
 * HOW: The channel writes that window's left and right edge in every line.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldStartWindow2(void)
{
    start_channel_2(WINDOW_2_EDGES);
}

/*
 * @routine C6:E470 WorldStartWindow2ForPill
 * WHAT IT DOES: Starts channel 2 for a shape cut out by the second window.
 * HOW: The second copy of the same code, next to the routines that draw a circle pulled long.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldStartWindow2ForPill(void)
{
    start_channel_2(WINDOW_2_EDGES);
}

/*
 * @routine C6:E072 WorldLightListStart
 * WHAT IT DOES: Starts channel 1 for a fixed colour that differs from line to line, with a list
 * longer than the screen to move through.
 * HOW: The list has 224 lines of full light, 240 in which the light goes down a step every
 * eight lines, and 224 lines without light. The screen begins at the first.
 * WAITS: no.
 * Entry: nothing. Exit: X, the list's last byte; carry clear.
 */
struct r_x16_c WorldLightListStart(void)
{
    enum { LIST = 0x8B56, FALLING = 0x8C36, DARK = 0x8D26, SCREEN = 224, STEP_LINES = 8, STEPS = 30 };
    u16 at, light;

    start_channel_1(FIXED_COLOUR);
    wr16(world_lines_upper_1, LIST);
    wr16(world_lines_lower_1, LIST + HALF_SCREEN);
    wr16(world_line_list_1a, FULL_LIGHT);
    move_up(AT(WORK_BANK, LIST + 1), AT(WORK_BANK, LIST), SCREEN - 1);
    wr16(world_argument_1, FULL_LIGHT - 1);
    wr16(world_look_x, FALLING);
    wr16(world_object_state, STEPS);
    do {
        at = rd16(world_look_x);
        light = rd16(world_argument_1);
        wr16(world_argument_1 + at, light);
        move_up(AT(WORK_BANK, at + 1), AT(WORK_BANK, at), STEP_LINES - 1);
        wr16(world_look_x, (u16)(rd16(world_look_x) + STEP_LINES));
        (void)dec16(world_argument_1);
    } while (dec16(world_object_state) != 0);
    wr16(world_light_list_dark, NO_LIGHT);
    move_up(AT(WORK_BANK, DARK + 1), AT(WORK_BANK, DARK), SCREEN - 1);
    return (struct r_x16_c){ DARK + SCREEN - 1, false };
}

/*
 * @routine C6:E568 WorldLightListMove
 * WHAT IT DOES: Moves the screen eight lines further through channel 1's list.
 * HOW: The places of both halves go up by eight bytes; with a list of light, a byte is a line.
 * WAITS: no.
 * Entry: nothing. Exit: carry, set if the lower half's place ran over.
 */
bool WorldLightListMove(void)
{
    bool c = false;

    wr16(world_lines_upper_1, (u16)(rd16(world_lines_upper_1) + 8));
    wr16(world_lines_lower_1, add16(rd16(world_lines_lower_1), 8, &c));
    return c;
}

/* Writes 48 lines of falling light through the work RAM port: 8 steps of two lines, then 8 of four. */
static void write_falling_light(void)
{
    u8 light = 0xF0;
    u8 step, line;

    for (step = 0; step < 8; step++) {
        wr8(WMDATA, light);
        wr8(WMDATA, light);
        light--;
    }
    for (step = 0; step < 8; step++) {
        for (line = 0; line < 4; line++) {
            wr8(WMDATA, light);
        }
        light--;
    }
}

/*
 * @routine C6:E170 WorldGroundLightStart
 * WHAT IT DOES: Starts channel 2 for a fixed colour that is full in the screen's upper half and
 * fades out below its middle.
 * HOW: The upper 112 lines have full light. The lower ones have none, but for the first 48,
 * in which it goes down in 16 steps from the middle one.
 * WAITS: no.
 * Entry: nothing. Exit: X, where the lower half's list lies.
 */
u16 WorldGroundLightStart(void)
{
    start_channel_2(FIXED_COLOUR);
    wr16(world_lines_upper_2, LIGHT_LIST);
    wr16(world_lines_lower_2, LIGHT_LOWER);
    wr16(world_line_lists_2, FULL_LIGHT);
    move_up(AT(WORK_BANK, LIGHT_LIST + 1), AT(WORK_BANK, LIGHT_LIST), HALF_SCREEN);
    wr16(world_ground_light_lower, NO_LIGHT);
    move_up(AT(WORK_BANK, LIGHT_LOWER + 1), AT(WORK_BANK, LIGHT_LOWER), HALF_SCREEN);
    wr16(WMADDL, LIGHT_LOWER);
    wr8(WMADDH, WORK_BANK);
    write_falling_light();
    return LIGHT_LOWER;
}

/*
 * @routine C6:E1FF WorldGroundLightMove
 * WHAT IT DOES: Writes the falling light again from the line the running object names.
 * HOW: The object's first own word is the line. What stood there before is not cleared: a script
 * that counts the line down leaves the darkness behind it.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, set if the place ran over.
 */
struct r_x16_c WorldGroundLightMove(void)
{
    u16 object = rd16(world_current_object);
    bool c = false;

    wr16(WMADDL, add16(rd16(world_object_tiles_above + object), LIGHT_LIST, &c));
    wr8(WMADDH, WORK_BANK);
    write_falling_light();
    return (struct r_x16_c){ object, c };
}

/*
 * @routine C6:E241 WorldLineWipeStart
 * WHAT IT DOES: Starts channel 2 for the first window's right edge and begins the change of the
 * window that a shared routine draws step by step.
 * HOW: The object's first own byte tells that routine which change it is, its second own word where
 * its tables lie. The first step is made at once by the next routine.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, set if the lower half's place ran over.
 */
struct r_x16_c WorldLineWipeStart(void)
{
    u16 object;

    start_channel_2(WINDOW_1_RIGHT);
    object = rd16(world_current_object);
    wr8(window_shape_work_50, rd8(world_object_tiles_above + object));
    wr8(window_shape_work_51, 0);
    wr16(window_shape_work_52, rd16(world_object_member_or_tiles + object));
    wr8(window_shape_work_54, WORK_BANK);
    return WorldLineWipeStep(LO(object));
}

/*
 * @routine C6:E27E WorldLineWipeStep
 * WHAT IT DOES: Makes one step of the window's change and shows the table it was drawn into.
 * HOW: Two tables of 224 bytes take turns, by the lowest bit of the step's number.
 * WAITS: no.
 * Entry: X, handed on to the shared routine. Exit: X, the object; carry, set if the lower half's
 * place ran over.
 */
struct r_x16_c WorldLineWipeStep(u8 x)
{
    u16 object, table;
    bool first;
    bool c = false;

    SystemWindowWipeEntry(x);
    object = rd16(world_current_object);
    first = (rd8(window_shape_work_51) & 1) != 0;
    table = rd16(world_object_member_or_tiles + object);
    if (!first) {
        table = (u16)(table + 2 * HALF_SCREEN);
    }
    wr16(world_lines_upper_2, table);
    wr16(world_lines_lower_2, add16(table, HALF_SCREEN, &c));
    return (struct r_x16_c){ object, c };
}

/*
 * @routine C6:E595 WorldLayer1HeaveStart
 * WHAT IT DOES: Starts channel 3 for moving layer 1 up and down line by line.
 * HOW: The channel writes the layer's downward scroll in every line. The wave's angle, in the
 * running object, begins at 0.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object.
 */
u16 WorldLayer1HeaveStart(void)
{
    u16 object;

    wr8(world_channel_3_upper_lines, 0xF0);
    wr8(world_channel_3_lower_lines, 0xF0);
    wr8(world_channel_3_end, 0);
    wr16(DMAP3, LAYER_1_DOWN);
    wr16(A1T3L, 0x8A4F);
    wr8(A1B3, WORK_BANK);
    wr8(DASB3, WORK_BANK);
    set8(world_line_channels, CHANNEL_3);
    object = rd16(world_current_object);
    wr8(world_object_tiles_above + object, 0);
    wr8(world_layer_2_x_high + object, 0);
    return object;
}

/* The wave at an angle, 1024 to the circle: from -4 to 3 dots. */
static u16 heave(u16 angle)
{
    u16 v = (u16)((rd16(fine_sine_table + angle) & 0xFF) << 2);

    if (angle < 0x200) {
        return HI(v);
    }
    /* At $200 itself the sine is 0 and this gives -256, not 0. */
    return (u16)(HI((u16)-v) | 0xFF00);
}

/*
 * @routine C6:E5C5 WorldLayer1HeaveMove
 * WHAT IT DOES: Draws the wave through layer 1 for this frame, a little further on than last time.
 * HOW: Two lists take turns, by a count in the object. Each of the 224 lines gets the layer's own
 * scroll and a sine; the angle goes on by 8 a line, and by 8 a frame for the first line. In the one line
 * whose angle is just half a circle the original adds -256 instead of 0.
 * WAITS: no.
 * Entry: nothing. Exit: X, the object; carry, set if the angle ran over.
 */
struct r_x16_c WorldLayer1HeaveMove(void)
{
    enum { LIST_ONE = 0x9796, LIST_TWO = 0x9A36, LINES = 224, ANGLE_STEP = 8 };
    u16 object, list, line, scroll;
    bool c = false;

    wr8(WMADDH, WORK_BANK);
    object = rd16(world_current_object);
    list = (rd8(world_object_member_or_tiles + object) & 1) != 0 ? LIST_ONE : LIST_TWO;
    wr16(WMADDL, list);
    wr16(world_lines_upper_3, list);
    wr16(world_lines_lower_3, (u16)(list + HALF_WORDS));
    (void)inc16(world_object_member_or_tiles + object);
    wr16(world_look_x, rd16(world_object_tiles_above + object));
    for (line = 0; line < LINES; line++) {
        scroll = heave(rd16(world_look_x) & 0x3FF);
        scroll = (u16)(scroll + rd16(world_object_foot_or_limit));
        wr8(WMDATA, LO(scroll));
        wr8(WMDATA, HI(scroll));
        wr16(world_look_x, (u16)(rd16(world_look_x) + ANGLE_STEP));
    }
    object = rd16(world_current_object);
    wr16(world_object_tiles_above + object, add16(rd16(world_object_tiles_above + object), ANGLE_STEP, &c));
    return (struct r_x16_c){ object, c };
}
