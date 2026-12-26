/* The field's picture registers, the values its line tables hand out, and the channels that carry them. */
#include "ct.h"

/* A scroll register takes two bytes, one after the other. */
static void write_zero_twice(u32 reg)
{
    wr8(reg, 0);
    wr8(reg, 0);
}

/*
 * @routine FD:C0D7 FieldSetScreenRegisters
 * WHAT IT DOES: Sets up the picture for the field: the screen mode, where each background finds its tiles
 * and its map, no scrolling, and which layers mix.
 * HOW: Mode 1 with background 3 in front. The first two backgrounds share one set of tiles, the third has
 * its own. Every background's map is two screens wide. Backgrounds 1 and 2 and the sprites are on the main
 * screen, and the fixed colour is black.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSetScreenRegisters(void)
{
    enum { MODE_1_BG3_FIRST = 0x09, BG1_BG2_SPRITES = 0x13, MIX_WITH_SUB_SCREEN = 0x02, BLACK = 0xE0 };

    wr8(BGMODE, MODE_1_BG3_FIRST);
    wr8(BG12NBA, 0x11);
    wr8(BG34NBA, 0x05);
    wr8(BG1SC, 0x69);
    wr8(BG2SC, 0x71);
    wr8(BG3SC, 0x79);
    wr8(OBSEL, 0);
    wr8(SETINI, 0);
    write_zero_twice(BG1HOFS);
    write_zero_twice(BG1VOFS);
    write_zero_twice(BG2HOFS);
    write_zero_twice(BG2VOFS);
    write_zero_twice(BG3HOFS);
    write_zero_twice(BG3VOFS);
    wr8(TM, BG1_BG2_SPRITES);
    wr8(CGWSEL, MIX_WITH_SUB_SCREEN);
    wr8(COLDATA, BLACK);
}

/*
 * @routine FD:C124 FieldSetLineValues
 * WHAT IT DOES: Writes the values the field's line tables point at: what the picture registers hold on the
 * lines of the map, and what they hold on the lines of the dialogue window.
 * HOW: For the map lines, each background's map address with its size bits, and the layers the map asked
 * for. For the window's lines, maps and scroll positions that put the window's frame in place, one pair for
 * a window at the top and one for a window at the bottom, and backgrounds 1 and 3 alone on the main screen.
 * The window's first and last lines show background 1 alone. Closes the dialogue window and works out the
 * shades of its background.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSetLineValues(void)
{
    enum { WINDOW_MAP = 0x1C, BG1_AND_BG3 = 0x05, BG1_ALONE = 0x01, BLACK = 0xE0, WHOLE_LINE = 0xFF00 };
    u8 v;

    v = rd8(bg1_map_page);
    v |= rd8(bg1_map_size);
    wr8(lines_map_addresses, v);
    v = rd8(bg2_map_page);
    v |= rd8(bg2_map_size);
    wr8(lines_map_addresses + 1, v);
    v = rd8(bg3_map_page);
    v |= rd8(bg3_map_size);
    wr8(lines_map_addresses + 2, v);
    wr8(lines_map_addresses + 3, 0);
    wr8(lines_dialogue_addresses, WINDOW_MAP);
    wr8(lines_dialogue_addresses + 1, rd8(bg2_map_page) | 0x01);
    wr8(lines_dialogue_addresses + 2, WINDOW_MAP);
    wr8(lines_dialogue_addresses + 3, 0);
    /* Across and down: background 1 and background 3 for a window at the top, then for one at the bottom. */
    wr16(top_dialogue_bg1_scroll, 0);
    wr16(top_dialogue_bg1_scroll + 2, 55);
    wr16(top_dialogue_bg3_scroll, 0);
    wr16(top_dialogue_bg3_scroll + 2, (u16)-15);
    wr16(bottom_dialogue_bg1_scroll, 0);
    wr16(bottom_dialogue_bg1_scroll + 2, (u16)-68);
    wr16(bottom_dialogue_bg3_scroll, 0);
    wr16(bottom_dialogue_bg3_scroll + 2, (u16)-138);
    wr16(lines_whole_window_one, WHOLE_LINE);
    wr16(lines_whole_window_two, WHOLE_LINE);
    wr8(lines_no_colour_one + 1, BLACK);
    wr8(lines_no_colour_two + 1, BLACK);
    wr8(lines_map_layers, rd8(map_main_layers));
    wr8(lines_map_layers + 1, rd8(map_sub_layers));
    wr8(lines_map_layers + 2, 0);
    wr8(lines_map_layers + 3, 0);
    wr8(lines_dialogue_layers, BG1_AND_BG3);
    wr8(lines_dialogue_layers + 1, 0);
    wr8(lines_dialogue_layers + 2, 0);
    wr8(lines_dialogue_layers + 3, 0);
    wr8(lines_dialogue_edge_layers, BG1_ALONE);
    wr8(lines_dialogue_edge_layers + 1, 0);
    wr8(lines_dialogue_edge_layers + 2, 0);
    wr8(lines_dialogue_edge_layers + 3, 0);
    wr8(dialogue_window_open_lines, 0);
    FieldMakeDialogueShades();
}

/*
 * @routine FD:C1EE FieldSetLineChannels
 * WHAT IT DOES: Points the eight channels that write registers line by line at the field's eight line
 * tables: the maps' addresses, the scroll positions of the three backgrounds, the layers, the first window,
 * the colour mixing and one edge of the second window.
 * HOW: Each channel reads through pointers in work RAM. The last channel writes the left edge of the second
 * window in one frame and the right edge in another, by the lowest bit of a counter. There are two sets of
 * tables; the low 4 bits of the picture state say which one is shown.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSetLineChannels(void)
{
    enum { CHANNELS = 8, CHANNEL_SIZE = 0x10, TABLES_BANK = 0x7F, TABLE_SIZE = 0x57, INDIRECT = 0x40 };
    u16 table;
    u8 i;

    wr8(DMAP0, INDIRECT | 4);
    wr8(DMAP1, INDIRECT | 3);
    wr8(DMAP2, INDIRECT | 3);
    wr8(DMAP3, INDIRECT | 3);
    wr8(DMAP4, INDIRECT | 4);
    wr8(DMAP5, INDIRECT | 1);
    wr8(DMAP6, INDIRECT | 1);
    wr8(DMAP7, INDIRECT | 0);
    wr8(BBAD0, LO(BG1SC));
    wr8(BBAD1, LO(BG1HOFS));
    wr8(BBAD2, LO(BG2HOFS));
    wr8(BBAD3, LO(BG3HOFS));
    wr8(BBAD4, LO(TM));
    wr8(BBAD5, LO(WH0));
    wr8(BBAD6, LO(CGADSUB));
    wr8(BBAD7, rd8(window_shape_step) & 0x01 ? LO(WH3) : LO(WH2));
    for (i = 0; i < CHANNELS; i++) {
        wr8(A1B0 + CHANNEL_SIZE * i, TABLES_BANK);
    }
    for (i = 0; i < CHANNELS; i++) {
        wr8(DASB0 + CHANNEL_SIZE * i, TABLES_BANK);
    }
    table = (rd8(line_table_state) & 0x0F) == 0 ? PTR(line_maps_one) : PTR(line_maps_two);
    for (i = 0; i < CHANNELS; i++) {
        wr16(A1T0L + CHANNEL_SIZE * i, (u16)(table + TABLE_SIZE * i));
    }
}
