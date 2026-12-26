/* The lists of commands that lay out a menu screen, and the windows with their frames. */
#include "ct.h"

enum {
    MAP_ROW = 0x40,             /* bytes of a row of 32 tiles */
    DATA_BANK = 0xFF,           /* where the lists and most of the menus' data lie */
    LIST_END = 0x80
};

/* Copies last + 1 bytes upwards. */
static void copy(u32 to, u32 from, u16 last)
{
    move_up(to, from, (u32)last + 1);
}

/* The first tile of a window design: 20 tiles each, from four times its number. */
static u8 design_tiles(u8 four_times, u8 again)
{
    bool carry = four_times >> 6 & 1;

    return add8((u8)(four_times * 4), again, &carry);
}

/*
 * @routine C2:ECDB MenuWindowDesignShow
 * WHAT IT DOES: Draws a window again in the design that is now chosen, with that design's colours, in the
 * palette of a saved game's window.
 * HOW: The design gives the first tile, the save's number the palette. Frame, inside and colours follow.
 * WAITS: no.
 * Entry: the design, the save's number, the window's size and place. Exit: nothing.
 */
void MenuWindowDesignShow(void)
{
    u8 four_times = (u8)(rd8(window_design_chosen) * 4);

    wr8(frame_first_tile, design_tiles(four_times, four_times));
    wr8(frame_attributes, (u8)((u8)(rd8(save_slot) + 1) * 4) | 0x03);
    MenuFrameDraw();
    MenuInsideDraw();
    MenuWindowDesignColours();
}

/*
 * @routine C2:ED08 MenuWindowDesignColours
 * WHAT IT DOES: Puts the chosen window design's eight colours into the palettes.
 * HOW: Sixteen bytes a design, to the upper half of the palette that the window's tiles use.
 * WAITS: no.
 * Entry: the design, the window's attributes. Exit: the palettes are marked as changed.
 */
void MenuWindowDesignColours(void)
{
    enum { COLOUR_BYTES = 0x10, DESIGN_COLOURS = 0xB210, PALETTES = 0x9490, PALETTE_BITS = 0x001C };
    u16 from = (u16)((rd16(window_design_chosen) & 0x0007) * COLOUR_BYTES + DESIGN_COLOURS);
    u16 to = (u16)((rd16(frame_attributes) & PALETTE_BITS) * 8 + PALETTES);

    copy(AT(0x7E, to), AT(DATA_BANK, from), COLOUR_BYTES - 1);
    inc16(palettes_changed);
}

/*
 * @routine C2:ED31 MenuCommandsRun
 * WHAT IT DOES: Runs a list of window commands: the way every menu screen's fixed parts are drawn.
 * HOW: Each command is its number and a record. A table tells how long the record is; it is copied to the
 * command's place in work RAM and the command is called through the jump table. A byte from $80 up ends the
 * list.
 * WAITS: no.
 * Entry: the list's place in the bank of the menus' data. Exit: the high byte is 0.
 */
u16 MenuCommandsRun(u16 list)
{
    for (;;) {
        u8 command = rd8(menu_data + list);
        u16 last;

        if (command & LIST_END) {
            return command;
        }
        list++;
        last = rd8(window_command_lengths + command);
        copy(window_command, AT(DATA_BANK, list), last);
        list = (u16)(list + last + 1);
        MenuCommandTable(command);
    }
}

/*
 * @routine C2:ED6F MenuCommandRecord
 * WHAT IT DOES: Copies a command's record to its place in work RAM.
 * HOW: The end of an older form of the loop over a list. Nothing found calls it.
 * WAITS: no.
 * Entry: last is the record's length less one, list the place of the command's number in the list.
 * Exit: nothing.
 */
void MenuCommandRecord(u16 last, u16 list)
{
    copy(window_command, AT(DATA_BANK, list + 1), last);
}

/*
 * @routine C2:EDAA MenuCommandWindow
 * WHAT IT DOES: Window command 4: draws a window, frame and inside.
 * HOW: The command for a frame, then the inside with the numbers it leaves.
 * WAITS: no.
 * Entry: the record: design (from $80 up: the chosen one), attributes, column and row, width and height.
 * Exit: nothing.
 */
void MenuCommandWindow(void)
{
    MenuCommandFrame();
    MenuInsideDraw();
}

/*
 * @routine C2:EDB0 MenuCommandFrame
 * WHAT IT DOES: Window command 18: draws only the frame of a window.
 * HOW: Sets the design and the place, then draws.
 * WAITS: no.
 * Entry: the record as for a whole window. Exit: the size of the inside is ready.
 */
void MenuCommandFrame(void)
{
    MenuWindowPrepare();
    MenuFrameDraw();
}

/*
 * @routine C2:EDB6 MenuCommandInside
 * WHAT IT DOES: Window command 20: draws only the inside of a window.
 * HOW: Sets the design and the place, takes the frame off the size and draws.
 * WAITS: no.
 * Entry: the record as for a whole window. Exit: nothing.
 */
void MenuCommandInside(void)
{
    MenuWindowPrepare();
    wr16(block_width, (u16)((rd16(window_command + 4) & 0x001F) - 2));
    wr16(block_height, (u16)((rd16(window_command + 5) & 0x003F) - 2));
    MenuInsideDraw();
}

/*
 * @routine C2:EDD3 MenuWindowPrepare
 * WHAT IT DOES: Works out a window's first tile, its attributes and its place in the tile map.
 * HOW: A design in the record is its number; one with bit 7 clear stands for the design the player chose.
 * Each design has 20 tiles.
 * WAITS: no.
 * Entry: the command's record. Exit: tile, attributes and address in work RAM.
 */
void MenuWindowPrepare(void)
{
    u8 design = rd8(window_command);
    u8 four_times;

    if ((design & 0x80) == 0) {
        design = rd8(window_design_chosen) & 0x07;
    }
    four_times = (u8)(design * 4);
    wr8(menu_work, four_times);
    wr8(frame_first_tile, design_tiles(four_times, rd8(menu_work)));
    wr8(frame_attributes, rd8(window_command + 1));
    MenuTilePlace();
}

/*
 * @routine C2:EDF6 MenuFrameDraw
 * WHAT IT DOES: Draws the frame of a window.
 * HOW: Twelve tiles: a top row of a corner, two edge tiles in turn and a corner, two tiles in turn for each
 * side, and a bottom row like the top one.
 * WAITS: no.
 * Entry: the window's address, size, first tile and attributes. Exit: the inside's width and height, and the
 * offset of the right side.
 */
void MenuFrameDraw(void)
{
    u16 width;

    wr16(second_block_place, rd16(block_place));
    width = (u16)((rd16(window_command + 4) & 0x001F) - 1);
    wr16(menu_work + 6, width);
    wr16(block_width, (u16)(width - 1));
    wr16(menu_work + 6, (u16)(rd16(menu_work + 6) * 2));
    wr16(block_height, (u16)((rd16(window_command + 5) & 0x003F) - 2));
    wr16(menu_work + 8, rd16(frame_first_tile));
    MenuFrameRow();
    MenuFrameSides();
    MenuFrameRow();
}

/*
 * @routine C2:EE23 MenuFrameRow
 * WHAT IT DOES: Draws the top or the bottom row of a window's frame.
 * HOW: The left corner and the two edge tiles are written, a block move copies the pair on over itself, and
 * the right corner, the last of the four tiles, goes behind them. A window without room for more keeps the
 * pair.
 * WAITS: no.
 * Entry: the row's address, its first tile, the inside's width. Exit: both go on to the next row.
 */
void MenuFrameRow(void)
{
    u16 at = rd16(second_block_place);
    u16 tile = rd16(menu_work + 8);
    u16 last;
    u16 end;

    wr16(menu_work + at, tile);
    wr16(menu_work + 2 + at, (u16)(tile + 1));
    wr16(menu_work + 4 + at, (u16)(tile + 2));
    at += 2;
    end = (u16)(at + 4);
    last = (u16)((u16)(rd16(block_width) - 2) * 2 - 1);
    if ((last & 0x8000) == 0) {
        copy(AT(0x7E, end), AT(0x7E, at), last);
        end = (u16)(end + last + 1);
    }
    tile = rd16(menu_work + 8) | 0x0003;
    wr16(menu_work + end, tile);
    wr16(menu_work + 8, (u16)(tile + 1));
    wr16(second_block_place, (u16)(rd16(second_block_place) + MAP_ROW));
}

/*
 * @routine C2:EE58 MenuFrameSides
 * WHAT IT DOES: Draws the left and right sides of a window's frame.
 * HOW: One tile on each side of a row; two pairs take turns downwards.
 * WAITS: no.
 * Entry: the first row's address, the sides' first tile, the height of the inside, the offset of the right
 * side. Exit: the address is that of the bottom row, the tile its first.
 */
void MenuFrameSides(void)
{
    u16 rows = rd16(block_height);

    if (rows != 0) {
        u16 at = rd16(second_block_place);

        do {
            u16 tile = rd16(menu_work + 8);
            u16 right;

            wr16(menu_work + at, tile);
            tile++;
            right = rd16(menu_work + 6);
            wr16(AT(0x7E, right) + at, tile);
            wr16(menu_work + 8, tile ^ 0x0003);
            at += MAP_ROW;
            rows--;
        } while (rows != 0);
        wr16(second_block_place, at);
    }
    wr16(menu_work + 8, (u16)((rd16(menu_work + 8) | 0x0003) + 1));
}

/*
 * @routine C2:EE7F MenuInsideDraw
 * WHAT IT DOES: Fills the inside of a window with its pattern.
 * HOW: The pattern is four by four tiles, made of the design's last eight. A table gives the order. The first
 * four rows are written; in the first of them only four tiles, which a block move copies on. The rows below
 * are copied from the ones four higher.
 * WAITS: no.
 * Entry: the window's address, first tile and attributes, the inside's width and height. Exit: nothing.
 */
void MenuInsideDraw(void)
{
    enum { PATTERN_ROW = 4, PATTERN_END = 0x0C };
    bool carry = false;
    u16 row;

    wr16(second_block_place, add16(rd16(block_place), MAP_ROW + 2, &carry));
    wr16(menu_work + 8, rd16(frame_first_tile));
    wr16(menu_work + 10, 0);
    do {
        u16 at;
        u16 i;

        wr16(menu_work + 6, rd16(block_width));
        at = rd16(second_block_place);
        i = rd16(menu_work + 10);
        for (;;) {
            u8 tile = rd8(window_pattern + i);

            wr8(menu_work + at, add8(tile, rd8(menu_work + 8), &carry));
            wr8(menu_work + 1 + at, rd8(menu_work + 9));
            at += 2;
            if (dec16(menu_work + 6) == 0) {
                break;
            }
            i = ((i + 1) & (PATTERN_ROW - 1)) | rd16(menu_work + 10);
            if (i == 0) {
                copy(AT(0x7E, at), AT(0x7E, at - PATTERN_ROW * 2), (u16)(rd16(menu_work + 6) * 2 - 1));
                break;
            }
        }
        carry = false;
        wr16(second_block_place, add16(rd16(second_block_place), MAP_ROW, &carry));
        row = add16(rd16(menu_work + 10), PATTERN_ROW, &carry) & PATTERN_END;
        wr16(menu_work + 10, row);
        if (row == 0) {
            break;
        }
    } while (dec16(block_height) != 0);
    if (row != 0) {
        return;
    }
    if (dec16(block_height) != 0) {
        u16 width = rd16(block_width);

        carry = width >> 15;
        wr16(block_width, (u16)(width * 2));
        dec16(block_width);
        wr16(block_place, add16(rd16(block_place), MAP_ROW + 2, &carry));
        MenuTileRowsCopy();
    }
}

/*
 * @routine C2:F332 MenuCommandMap
 * WHAT IT DOES: Window command 8: sets the place in the tile map that the next commands draw at.
 * HOW: Takes the address from the record.
 * WAITS: no.
 * Entry: the record. Exit: nothing.
 */
void MenuCommandMap(void)
{
    wr16(tile_map_place, rd16(window_command));
}

/*
 * @routine C2:F337 MenuCommandLineTable
 * WHAT IT DOES: Window command 12: sets up one of the channels that change a register from line to line.
 * HOW: Writes the channel's own registers: how it works and which register it feeds, where its table lies,
 * and bank $7E for the table and for what the table points at. The tables stand 128 bytes apart by the
 * channel's number; the place is also noted as the one the next commands write to.
 * WAITS: no.
 * Entry: the record: the address of the channel's registers, then the word for the first two. Exit: nothing.
 */
void MenuCommandLineTable(void)
{
    enum { TABLE_BANK = 4, DATA_BANK_OF_TABLE = 7, TABLES = 0x9000 };
    u32 channel = rd16(window_command);
    u16 table;

    wr8(channel + TABLE_BANK, 0x7E);
    wr8(channel + DATA_BANK_OF_TABLE, 0x7E);
    wr16(channel, rd16(window_command + 2));
    table = (u16)((rd16(window_command) & 0x00F0) * 8 + TABLES);
    wr16(tile_map_place, table);
    wr16(channel + 2, table);
}

/*
 * @routine C2:F362 MenuCommandBytesWide
 * WHAT IT DOES: The next command with the index registers made 16 bits wide first.
 * HOW: Goes on into it. Nothing found calls it.
 * WAITS: no.
 * Entry: as the next. Exit: as the next.
 */
void MenuCommandBytesWide(void)
{
    MenuCommandBytes();
}

/*
 * @routine C2:F364 MenuCommandBytes
 * WHAT IT DOES: Window commands 10 and 14: copies bytes from the menus' data to the present place in
 * work RAM, for tables, colours and ready tile maps.
 * HOW: The first byte of the data is their number.
 * WAITS: no.
 * Entry: the record: where the data lie; the present place. Exit: nothing.
 */
void MenuCommandBytes(void)
{
    u16 from = rd16(window_command);
    u8 last = (u8)(rd8(menu_data + from) - 1);
    u16 to = rd16(tile_map_place);

    copy(AT(0x7E, to), AT(DATA_BANK, from + 1), last);
}
