/* The map of the whole era on one screen: the world shrunk into a mode 7 picture
   that turns in, with the era's name. */
#include "ct.h"

enum { ENGINE_BANK = 0xC2, WORK_BANK = 0x7E, TABLE_BANK = 0xC6, STATE_ERA_MAP = 6 };

/* Object scripts of this screen: colours in, and later out again. */
enum { SCRIPT_FADE_IN = VER(0x69F8, 0x694C) };

/* The map in mode 7: 96 blocks across and 64 down, each one dot wide and two high. */
enum { BLOCKS_ACROSS = 0x60, BLOCKS_DOWN = 0x40, DOT_ROW = 8, DOT_TILE = 64, STRIP_BYTES = 0x300 };

/* The worlds, numbered from $01F0; two of them are drawn in a way of their own. */
enum { WORLD_FOURTH = 0x1F3, WORLD_SIXTH = 0x1F5 };

/* A transfer on channel 7 that the processor waits for: `count` bytes to where VMADDL points. */
static void send_to_vram(u16 vram, u8 step, u16 mode, u16 source, u8 bank, u16 count)
{
    wr16(VMADDL, vram);
    wr8(VMAIN, step);
    wr16(DMAP7, mode);
    wr16(A1T7L, source);
    wr8(A1B7, bank);
    wr16(DAS7L, count);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C2:631F WorldShowEraMap
 * WHAT IT DOES: The screen with the whole era's map: builds it, shows it until the player
 * closes it, and fades it out.
 * HOW: The caller has saved the world map. The mode 7 picture, the name and the marks' graphics are
 * made, an object that turns the picture is started, and it runs until that object sets
 * another state. At the end mode 1 is noted again and the interrupts go off.
 * WAITS: every vertical blank until the state changes, and 17 more for the fade.
 * Entry: the screen is dark and the interrupts are off. Exit: the same.
 */
void WorldShowEraMap(void)
{
    wr8(world_object_y_speed_fraction, 0x07);
    wr8(OBSEL, 0x63);
    wr8(world_colour_maths_where, 0);
    wr8(world_colour_maths_layers, 0x20);
    WorldClearVideoMemory();
    WorldClearTransfers();
    WorldClearObjects();
    WorldDrawEraName();
    WorldSetEraBackdrop();
    WorldBuildEraPicture();
    send_to_vram(0x6000, 0x80, 0x1801, 0xF500, TABLE_BANK, 0x20);
    send_to_vram(0x6020, 0x80, 0x1801, 0xF520, TABLE_BANK, 0x20);
    wr16(world_colours, 0);
    move_up(world_sprite_colours_era_map, era_map_sprite_colours, 0x21);
    WorldStartObject(at_WorldEraTurnObject);
    WorldStartScript(ENGINE_BANK, SCRIPT_FADE_IN);
    set8(world_picture_flags, 0x03);
    wr8(NMITIMEN, 0x81);
    do {
        WorldLoopWaitFrame();
    } while (rd8(world_main_state) == STATE_ERA_MAP);
    WorldWaitFrames(17);
    wr8(world_object_y_speed_fraction, 0x09);
    wr8(OBSEL, 0x60);
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
}

/*
 * @routine C2:63DF WorldBuildEraPicture
 * WHAT IT DOES: Makes the shrunk picture of the world and its tile map.
 * HOW: Unpacks the world's graphics, takes one dot of each tile, draws a dot for each half
 * block of both layers, and writes the tile map.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldBuildEraPicture(void)
{
    struct r_a16_x16_c r;

    WorldUnpackLayerTiles();
    r = WorldSampleTiles();
    wr16(world_object_tiles, 0x5800);
    wr16(world_tile_kinds_pointer, 0x4000);
    wr16(world_object_y_fraction, 0x3800);
    wr16(world_trail_try, 0x3000);
    WorldDrawEraPicture(r.a);
    WorldSendEraTileMap();
}

/*
 * @routine C2:6400 WorldSampleTiles
 * WHAT IT DOES: Notes the colour of one dot of each of the world's 896 tiles, for the shrunk map.
 * HOW: The dot in the third row and fourth column. Its four bits lie in four bytes of the
 * tile, 32 bytes each; the highest is taken first.
 * WAITS: no.
 * Entry: the unpacked tiles at 7F:9000. Exit: A, the number of tiles; X, the list's place; carry set.
 */
struct r_a16_x16_c WorldSampleTiles(void)
{
    static const u8 planes[] = { 0x15, 0x14, 0x05, 0x04 };
    bool c = false;
    u8 i;

    wr16(WMADDL, 0xAB25);
    wr8(WMADDH, WORK_BANK);
    wr16(world_look_x, 0);
    do {
        wr16(world_object_tiles, (u16)((rd16(world_look_x) << 5) + 0x9000));
        wr8(world_argument_1, 0);
        for (i = 0; i < 4; i++) {
            c = WorldSampleBit(planes[i], c);
        }
        wr8(WMDATA, rd8(world_argument_1));
        inc16(world_look_x);
    } while (rd16(world_look_x) != 0x380);
    return (struct r_a16_x16_c){ 0x380, 0xAB25, true };
}

/*
 * @routine C2:6453 WorldSampleBit
 * WHAT IT DOES: Adds one bit of a tile's fourth column to the colour being put together.
 * HOW: Four turns to the left bring bit 4 into the carry, and one more into the colour.
 * WAITS: no.
 * Entry: Y, the byte in the tile; the carry given does not matter. Exit: carry, the bit that left the colour.
 */
bool WorldSampleBit(u16 at, bool c)
{
    u8 row = rd8(AT(0x7F, rd16(world_object_tiles)) + at);
    u8 colour = rd8(world_argument_1);

    (void)c;
    wr8(world_argument_1, (u8)(colour << 1 | (row >> 4 & 1)));
    return (colour & 0x80) != 0;
}

/* Where a block's four tiles are described: eight bytes a block. */
static void note_block(u32 map, u32 blocks)
{
    u16 at = rd16(world_look_y_or_script_wait);
    u16 block = rd16(AT(WORK_BANK, rd16(map)) + at) & 0xFF;

    wr16(world_other_y_or_animation_wait, (u16)((block << 3) + rd16(blocks)));
}

/*
 * @routine C2:645C WorldDrawEraPicture
 * WHAT IT DOES: Draws the world shrunk: each block of the map becomes two dots, one above the other.
 * HOW: For each block the second layer of the map is drawn over the first, except in the world
 * numbered $01F5,
 * which has the first alone. The dots go into mode 7 tiles, 64 bytes each, in a
 * strip of 12 tiles. After every four rows of blocks the strip is sent to video memory, from
 * tile 1 on, and cleared.
 * WAITS: no.
 * Entry: the places of both maps and of their blocks are noted. The high byte of A is part of
 * the length of the first clearing: 3 in the game. Exit: nothing.
 */
void WorldDrawEraPicture(u16 a)
{
    u16 strip = rd16(world_strip_pointer);

    wr16(world_try_x, strip);
    wr8(world_argument_1 + strip, 0);
    move_up(AT(WORK_BANK, strip + 1), AT(WORK_BANK, strip), (u32)W(HI(a), 0xFE) + 1);
    wr16(world_other_x, DOT_TILE);
    wr16(world_look_x, 0);
    do {
        wr16(world_look_y_or_script_wait, 0);
        do {
            note_block(world_object_tiles, world_object_y_fraction);
            WorldDrawEraBlock();
            if (rd16(place_number) != WORLD_SIXTH) {
                note_block(world_tile_kinds_pointer, world_trail_try);
                WorldDrawEraBlock();
            }
            inc16(world_look_y_or_script_wait);
            if ((rd16(world_look_y_or_script_wait) & (DOT_ROW - 1)) == 0) {
                wr16(world_try_x, (u16)(rd16(world_try_x) + DOT_TILE - DOT_ROW + 1));
            } else {
                inc16(world_try_x);
            }
        } while (rd16(world_look_y_or_script_wait) < BLOCKS_ACROSS);
        wr16(world_object_tiles, (u16)(rd16(world_object_tiles) + BLOCKS_ACROSS));
        wr16(world_tile_kinds_pointer, (u16)(rd16(world_tile_kinds_pointer) + BLOCKS_ACROSS));
        /* Back to the strip's left edge, two rows of dots further down. */
        wr16(world_try_x, (u16)(rd16(world_try_x) - (STRIP_BYTES - 2 * DOT_ROW)));
        inc16(world_look_x);
        if ((rd16(world_look_x) & 3) == 0) {
            wr16(VMADDL, rd16(world_other_x));
            wr16(A1T7L, rd16(world_strip_pointer));
            wr16(DAS7L, STRIP_BYTES);
            wr16(DMAP7, 0x1900);
            wr8(VMAIN, 0x80);
            wr8(A1B7, rd8(world_strip_pointer_bank));
            wr8(MDMAEN, 0x80);
            strip = rd16(world_strip_pointer);
            wr16(world_try_x, strip);
            wr16(world_argument_1 + strip, 0);
            move_up(AT(WORK_BANK, strip + 1), AT(WORK_BANK, strip), STRIP_BYTES - 1);
            wr16(world_other_x, (u16)(rd16(world_other_x) + STRIP_BYTES));
        }
    } while (rd16(world_look_x) < BLOCKS_DOWN);
}

/* One dot of a block: the colour its tile stands for, in the tile's palette. Colour 0 is see-through. */
static void draw_dot(u16 tile_at, u32 palette, u16 dot_at)
{
    u16 tile = rd16(AT(WORK_BANK, rd16(world_other_y_or_animation_wait)) + tile_at) & 0x3FF;
    u8 colour = rd8(world_tile_colours + tile);

    if (colour != 0) {
        colour |= rd8(palette);
        colour = WorldFilterEraColour(colour);
        wr8(AT(WORK_BANK, rd16(world_try_x)) + dot_at, colour);
    }
}

/*
 * @routine C2:653E WorldDrawEraBlock
 * WHAT IT DOES: Draws one block of the map as two dots.
 * HOW: The upper dot stands for the block's upper right tile, the lower one for its lower
 * right one. The colour noted for the tile and the tile's palette make the dot.
 * WAITS: no.
 * Entry: the places of the block's tiles and of the dots are noted. Exit: nothing.
 */
void WorldDrawEraBlock(void)
{
    u16 block = rd16(world_other_y_or_animation_wait);

    wr8(world_argument_1, (u8)((rd8(AT(WORK_BANK, block) + 3) & 0x1C) << 2));
    block = rd16(world_other_y_or_animation_wait);
    wr8(world_argument_2, (u8)((rd8(AT(WORK_BANK, block) + 7) & 0x1C) << 2));
    draw_dot(2, world_argument_1, 0);
    draw_dot(6, world_argument_2, DOT_ROW);
}

/*
 * @routine C2:658E WorldFilterEraColour
 * WHAT IT DOES: Leaves out colours that would not look right on the shrunk map.
 * HOW: They become colour 0. In the world numbered $01F3 these are $40 to $4E,
 * elsewhere $0F, $2F and $24 to $2B.
 * WAITS: no.
 * Entry: A, the colour. Exit: A, the colour or 0.
 */
u8 WorldFilterEraColour(u8 colour)
{
    if (rd16(place_number) == WORLD_FOURTH) {
        return colour >= 0x40 && colour < 0x4F ? 0 : colour;
    }
    if (colour == 0x0F || colour == 0x2F || (colour >= 0x24 && colour < 0x2C)) {
        return 0;
    }
    return colour;
}

/*
 * @routine C2:65B2 WorldSendEraTileMap
 * WHAT IT DOES: Sends the tile map of the shrunk world: 12 by 16 tiles in the third column and seventh row.
 * HOW: The picture's tiles are numbered from 1, row by row. The map is made in work RAM, 32
 * bytes a row and cleared around the picture, and sent to the low bytes of video memory, whose rows are
 * 128 long.
 * WAITS: no.
 * Entry: the screen is dark. Exit: X, the length of a row; carry clear.
 */
struct r_x16_c WorldSendEraTileMap(void)
{
    u16 at, column;
    u8 tile;

    wr16(era_map_buffer, 0);
    move_up(era_map_buffer + 1, era_map_buffer, 0x3FF);
    wr8(world_argument_1, 2);
    wr8(world_argument_2, 6);
    wr16(world_object_tiles, PTR(era_map_buffer));
    wr8(WRMPYA, rd8(world_argument_2));
    wr8(WRMPYB, 0x20);
    at = rd16(world_object_tiles);
    wr16(world_object_tiles, (u16)(at + rd16(RDMPYL)));
    column = rd16(world_argument_1) & 0xFF;
    wr16(world_object_tiles, (u16)(column + rd16(world_object_tiles)));
    wr8(world_look_x, 1);
    wr8(world_look_y_or_script_wait, 0);
    do {
        for (at = 0; at < 12; at++) {
            tile = rd8(world_look_x);
            wr8(AT(WORK_BANK, rd16(world_object_tiles)) + at, tile);
            inc8(world_look_x);
        }
        wr16(world_object_tiles, (u16)(rd16(world_object_tiles) + 0x20));
        inc8(world_look_y_or_script_wait);
    } while (rd8(world_look_y_or_script_wait) != 16);

    wr8(world_argument_1, 0x20);
    wr8(world_other_x, 0);
    wr8(world_object_animation_bank, 0);
    wr16(world_look_y_or_script_wait, PTR(era_map_buffer));
    do {
        wr16(VMADDL, rd16(world_other_x));
        wr8(VMAIN, 0);
        wr16(DMAP7, 0x1800);
        wr16(A1T7L, rd16(world_look_y_or_script_wait));
        wr8(A1B7, WORK_BANK);
        wr16(DAS7L, 0x20);
        wr8(MDMAEN, 0x80);
        wr16(world_other_x, (u16)(rd16(world_other_x) + 0x80));
        wr16(world_look_y_or_script_wait, (u16)(rd16(world_look_y_or_script_wait) + 0x20));
    } while (dec8(world_argument_1) != 0);
    return (struct r_x16_c){ 0x20, false };
}

/* Seven lines of each brightness of blue, from the one at $0000 up to where the count comes to 16. */
static void blue_lines(void)
{
    u8 blue, line;

    do {
        blue = rd8(world_argument_1) | 0x80;
        for (line = 0; line < 7; line++) {
            wr8(WMDATA, blue);
        }
        inc8(world_argument_1);
    } while (rd8(world_argument_1) != 0x10);
}

/*
 * @routine C2:68F4 WorldSetEraBackdrop
 * WHAT IT DOES: Makes the background of the era's map a blue that grows brighter down the screen.
 * HOW: Channel 1 writes the fixed colour in every line, from a list of 224 bytes, seven
 * lines a step. The second half of the list ought to end at brightness 32, but the original
 * compares with 16 again: it goes on through all 256 values and writes 1792 bytes in the place of 112, over
 * the 1680 behind them.
 * WAITS: no.
 * Entry: nothing. Exit: X is 0, carry set.
 */
struct r_x16_c WorldSetEraBackdrop(void)
{
    wr16(WMADDL, 0x8B56);
    wr8(WMADDH, WORK_BANK);
    wr8(world_argument_1, 0);
    blue_lines();
    blue_lines();
    wr8(world_channel_1_upper_lines, 0xF0);
    wr8(world_channel_1_lower_lines, 0xF0);
    wr8(world_channel_1_end, 0);
    wr16(world_lines_upper_1, 0x8B56);
    wr16(world_lines_lower_1, 0x8BC6);
    wr16(DMAP1, 0x3240);
    wr16(A1T1L, 0x8A35);
    wr8(A1B1, WORK_BANK);
    wr8(DASB1, WORK_BANK);
    set8(world_line_channels, 0x02);
    return (struct r_x16_c){ 0, true };
}

/*
 * @routine C2:6965 WorldDrawEraName
 * WHAT IT DOES: Writes the name of the era for the map's screen and sends it to video memory.
 * HOW: A table has the text for each world. Two of them depend on what has happened: the third
 * world has another name while the story counter is under $36, and the second while a bit is clear.
 * The text goes through the same routines as every window, all its letters in one step.
 * WAITS: no.
 * Entry: the screen is dark. Exit: nothing.
 */
void WorldDrawEraName(void)
{
    enum { NAME_SECOND = 0x6B, NAME_THIRD = 0x6C, NAME_UNKNOWN = 0x6F };
    u16 world, name;

    WorldPlaceNameClear();
    world = (u16)((rd16(place_number) & 0x1FF) - 0x1F0);
    name = rd16(era_map_names + world);
    wr16(text_number, name);
    if (LO(name) == NAME_THIRD) {
        if (rd8(world_story_point) < 0x36) {
            wr8(text_number, NAME_UNKNOWN);
        }
    } else if (LO(name) == NAME_SECOND) {
        if ((rd8(world_era_name_known) & 1) == 0) {
            wr8(text_number, NAME_UNKNOWN);
        }
    }
    wr16(text_list_pointer, 0xF400);
    wr8(text_list_bank, TABLE_BANK);
    wr8(text_manner, 2);
    wr16(text_letters_pointer, 0x8621);
    wr8(text_letters_pointer_bank, WORK_BANK);
    TextStart();
    wr8(text_letters_per_call, VER(12, 10));
    TextStep();
    send_to_vram(0x6200, 0x80, 0x1801, 0x8621, WORK_BANK, 0x400);
}
