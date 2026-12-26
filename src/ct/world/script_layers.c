/* Objects that world scripts start to move the picture's layers: drifting, waving and sliding. */
#include "ct.h"

enum { WORK_BANK = 0x7E, WORLD_HELD = 0x10, LINES_CHANNEL = 0x02 };

/* The wave of layer 3: 64 lines, twice in a row, so that the list can begin at any line of them. */
enum { WAVE_LIST = 0xA925, WAVE_BYTES = 0x80 };

/* Layer 3 goes along with the map: adds how far the map has moved since the last time. */
static void follow_map(void)
{
    u16 v = rd16(world_object_member_or_tiles);

    wr16(world_object_member_or_tiles, (u16)(v + rd16(world_moved_x)));
    v = rd16(world_object_target_x);
    wr16(world_object_target_x, (u16)(v + rd16(world_moved_y)));
}

static void clear_map_steps(void)
{
    wr16(world_moved_x, 0);
    wr16(world_moved_y, 0);
}

/*
 * @routine C2:75C3 WorldLayer3Drift
 * WHAT IT DOES: The object that lets layer 3, clouds or the like, drift over the world.
 * HOW: One dot to the right every fourth frame and one up every eighth, and along with the
 * map's own scrolling. Nothing moves while the world is held.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldLayer3Drift(void)
{
    u16 object;

    if (rd8(world_epoch_status) & WORLD_HELD) {
        return false;
    }
    object = rd16(world_current_object);
    inc16(world_object_tiles_above + object);
    if ((rd16(world_object_tiles_above + object) & 3) == 0) {
        dec16(world_object_member_or_tiles);
    }
    if ((rd16(world_object_tiles_above + object) & 7) == 0) {
        inc16(world_object_target_x);
    }
    follow_map();
    clear_map_steps();
    return false;
}

/*
 * @routine C2:75FD WorldLayer3WaveDrift
 * WHAT IT DOES: Lets layer 3 drift while another object makes it wave.
 * HOW: One dot to the right and one up every fourth frame, and along with the map. The wave's
 * list is a word a line; so that the wave stays with the picture its start moves by two bytes for each
 * dot the map scrolls down or up, and stays inside its 64 lines.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldLayer3WaveDrift(void)
{
    u16 object, start;

    if (rd8(world_epoch_status) & WORLD_HELD) {
        return false;
    }
    object = rd16(world_current_object);
    inc16(world_object_tiles_above + object);
    if ((rd16(world_object_tiles_above + object) & 3) == 0) {
        dec16(world_object_member_or_tiles);
        inc16(world_object_target_x);
    }
    follow_map();
    wr16(world_moved_y, (u16)(rd16(world_moved_y) << 1));
    start = rd16(world_wave_list);
    start = (u16)(start + rd16(world_moved_y));
    if (start < WAVE_LIST) {
        start = (u16)(start + WAVE_BYTES);
    } else if (start >= WAVE_LIST + WAVE_BYTES) {
        start = (u16)(start - WAVE_BYTES);
    }
    wr16(world_wave_list, start);
    clear_map_steps();
    return false;
}

/*
 * @routine C2:7652 WorldLayer3Wave
 * WHAT IT DOES: The object that makes layer 3 wave from side to side.
 * HOW: Channel 1 writes the layer's scroll in every line, from a list that repeats every 64
 * lines. A line is a quarter of a sine added to the layer's place; the sine moves on by 16 a line and
 * by 1 a frame. While the screen is dark the channel is off, and while the world is held nothing changes.
 * WAITS: no.
 * Entry: X, the object. Exit: carry clear, the object goes on.
 */
bool WorldLayer3Wave(u16 object)
{
    u16 phase, line, swing;

    if (rd8(world_object_x_speed) & 0x80) {
        clear8(world_line_channels, LINES_CHANNEL);
        return false;
    }
    if (rd8(world_epoch_status) & WORLD_HELD) {
        return false;
    }
    if (rd8(world_object_state + object) == 0) {
        inc8(world_object_state + object);
        wr8(world_object_tiles_above + object, 0);
        wr8(world_layer_2_x_high + object, 0);
        wr16(world_wave_list, WAVE_LIST);
    }
    wr8(world_wave_lines_1, 0xC0);
    wr8(world_wave_lines_2, 0xC0);
    wr8(world_wave_lines_3, 0xC0);
    wr8(world_wave_lines_4, 0xA0);
    wr8(world_wave_end, 0);
    wr16(DMAP1, 0x1142);
    wr16(A1T1L, 0xA918);
    wr8(A1B1, WORK_BANK);
    wr8(DASB1, WORK_BANK);
    set8(world_line_channels, LINES_CHANNEL);
    wr16(world_object_tiles, WAVE_LIST);
    wr8(world_object_x_fraction, WORK_BANK);
    phase = rd16(world_object_tiles_above + object);
    wr16(world_look_y_or_script_wait, phase);
    wr16(world_object_tiles_above + object, (u16)(phase + 1));
    for (line = 0; line != WAVE_BYTES; line += 2) {
        wr16(world_look_x, WorldSineFine(rd16(world_look_y_or_script_wait)).a);
        wr16(world_look_y_or_script_wait, (u16)(rd16(world_look_y_or_script_wait) + 0x10));
        swing = rd16(world_look_x);
        if (swing & 0x8000) {
            swing = (swing >> 2) | 0xC000;
        } else {
            swing >>= 2;
        }
        swing = (u16)(swing + rd16(world_object_member_or_tiles));
        wr16(rd24(world_object_tiles) + line, swing);
    }
    move_up(AT(WORK_BANK, WAVE_LIST + WAVE_BYTES), AT(WORK_BANK, WAVE_LIST), WAVE_BYTES);
    return false;
}

/* Slides layer 3 at a steady speed, given in 65536ths of a dot, and along with the map. */
static void slide_layer3(u16 across_low, u16 across, u16 down_low, u16 down)
{
    u16 object;
    u8 state;

    if (rd8(world_epoch_status) & WORLD_HELD) {
        return;
    }
    object = rd16(world_current_object);
    state = rd8(world_object_state + object);
    if (state == 0) {
        inc16(world_object_state + object);
        wr16(world_object_x_speed_fraction + object, across_low);
        wr16(world_object_x_speed + object, across);
        wr16(world_object_y_speed_fraction + object, down_low);
        wr16(world_object_y_speed + object, down);
    }
    wr16(world_object_x + object, rd16(world_object_member_or_tiles));
    wr16(world_object_y + object, rd16(world_object_target_x));
    object = WorldMoveObject();
    wr16(world_object_member_or_tiles, rd16(world_object_x + object));
    wr16(world_object_target_x, rd16(world_object_y + object));
    follow_map();
    clear_map_steps();
}

/*
 * @routine C2:7702 WorldLayer3Slide
 * WHAT IT DOES: The object that slides layer 3 across the world, a little more than three dots to
 * the right and two up each frame.
 * HOW: Uses the object's own place and speed for the fractions: the layer's scroll goes in, one
 * step is made, and it comes out again.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldLayer3Slide(void)
{
    slide_layer3(0x8931, 0xFFFC, 0, 2);
    return false;
}

/*
 * @routine C2:7759 WorldLayer3Interlace
 * WHAT IT DOES: An object that makes every second line of layer 3 wave and leaves the others still.
 * HOW: Channel 1 writes the layer's scroll in every line. The even lines get the plain scroll, the
 * odd ones a sine on top, one step of angle a line. The angle is meant to be the object's own, but
 * the original reads and counts up the word at $01E2: X no longer holds the object, it holds the end of the
 * loop before.
 * WAITS: no.
 * Entry: X, the object. Exit: carry clear, the object goes on.
 */
bool WorldLayer3Interlace(u16 object)
{
    u16 line, phase, swing;

    if (rd8(world_object_x_speed) & 0x80) {
        clear8(world_line_channels, LINES_CHANNEL);
        return false;
    }
    if (rd8(world_epoch_status) & WORLD_HELD) {
        return false;
    }
    if (rd8(world_object_state + object) == 0) {
        inc8(world_object_state + object);
        wr8(world_object_tiles_above + object, 0);
        wr8(world_layer_2_x_high + object, 0);
    }
    wr8(world_channel_1_upper_lines, 0xF0);
    wr8(world_channel_1_lower_lines, 0xF0);
    wr8(world_channel_1_end, 0);
    wr16(world_lines_upper_1, 0x8B56);
    wr16(world_lines_lower_1, 0x8C36);
    wr16(DMAP1, 0x1142);
    wr16(A1T1L, 0x8A35);
    wr8(A1B1, WORK_BANK);
    wr8(DASB1, WORK_BANK);
    set8(world_line_channels, LINES_CHANNEL);
    for (line = 0; line != 0x1C0; line += 4) {
        wr16(world_line_list_1a + line, rd16(world_object_member_or_tiles));
    }
    phase = rd16(world_object_tiles_above + line);
    wr16(world_look_y_or_script_wait, phase);
    wr16(world_object_tiles_above + line, (u16)(phase + 4));
    for (line = 2; line != 0x1C2; line += 4) {
        swing = WorldSineFine(rd16(world_look_y_or_script_wait)).a;
        inc16(world_look_y_or_script_wait);
        swing = (u16)(swing + rd16(world_object_member_or_tiles));
        wr16(world_line_list_1a + line, swing);
    }
    return false;
}

/*
 * @routine C2:77F2 WorldLayer3SlideFast
 * WHAT IT DOES: The object that slides layer 3 across the world fast, about 17 dots to the right and
 * 10 down each frame.
 * HOW: The same as the slower one, with another speed.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldLayer3SlideFast(void)
{
    slide_layer3(0xADF4, 0xFFEE, 0, 0xFFF6);
    return false;
}

/*
 * @routine C2:7849 WorldLayer1Creep
 * WHAT IT DOES: The object that moves the first layer by one dot every fourth frame.
 * HOW: Asks the map's own scrolling for one dot to the right on the first layer.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear, the object goes on.
 */
bool WorldLayer1Creep(void)
{
    u16 object = rd16(world_current_object);

    inc8(world_object_tiles_above + object);
    if ((rd8(world_object_tiles_above + object) & 3) == 0) {
        wr8(world_argument_2, 1);
        wr8(world_argument_1, 1);
        WorldScrollAcross();
    }
    return false;
}
