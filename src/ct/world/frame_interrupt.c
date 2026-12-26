/* The world map's vertical blank: sending sprites, colours, tiles and registers, and waiting for it. */
#include "ct.h"

/* What the picture flags at $4C mean. */
enum {
    PICTURE_READY = 0x01,           /* a whole frame is built; without it the interrupt does nothing */
    PICTURE_COLOURS = 0x02          /* the palette changed and has to go out */
};

/* The strips' data for video memory is built from here on. */
enum { STRIP_BUFFER = 0xF000, STRIP_BUFFER_BANK = 0x7E };

/* One entry of the list of transfers to video memory at $60 is 8 bytes: source (3),
   place in video memory (2), length (2), how the address steps (1). */
enum { TRANSFER_SIZE = 8, TRANSFERS_SIZE = 128 };

/* A copy in work RAM and the register it goes to. */
struct register_copy {
    u32 copy, reg;
};

/* Registers that take a low and a high byte. */
static const struct register_copy pair_copies[] = {
    { world_object_y_speed, BG1HOFS }, { world_layer_1_x_high, BG1HOFS },
    { world_object_foot_or_limit, BG1VOFS }, { world_object_old_way, BG1VOFS },
    { world_object_tiles_above, BG2HOFS }, { world_layer_2_x_high, BG2HOFS },
    { world_object_way, BG2VOFS }, { world_object_plan, BG2VOFS },
    { world_object_member_or_tiles, BG3HOFS }, { world_layer_3_x_high, BG3HOFS },
    { world_object_target_x, BG3VOFS }, { world_layer_3_y_high, BG3VOFS },
    { world_object_target_y, M7A }, { world_matrix_a_high, M7A },
    { world_object_x_distance_or_tiles, M7B }, { world_matrix_b_high, M7B },
    { world_object_y_distance, M7C }, { world_matrix_c_high, M7C },
    { world_matrix_d_or_command_state, M7D }, { world_matrix_d_high, M7D },
    { world_middle_x_or_object_goal, M7X }, { world_object_new_colours, M7X },
    { world_middle_y, M7Y }, { world_object_new_colours_bank, M7Y }
};

/* The windows, the layers shown and the colour maths. */
static const struct register_copy single_copies[] = {
    { world_window_layers_1_2, W12SEL }, { world_window_layers_3_4, W34SEL },
        { world_window_sprites_colour, WOBJSEL },
    { world_window_1_left, WH0 }, { world_window_1_right, WH1 }, { world_window_2_left, WH2 },
        { world_window_2_right, WH3 },
    { world_window_logic_layers, WBGLOG }, { world_window_logic_sprites, WOBJLOG },
    { world_main_screen, TM }, { world_sub_screen, TS }, { world_window_main, TMW },
        { world_window_sub, TSW },
    { world_colour_maths_where, CGWSEL }, { world_colour_maths_layers, CGADSUB }
};

/* Words that go into the tables the screen reads line by line. */
static const struct register_copy line_table_copies[] = {
    { world_lines_upper_1, world_line_table_1 }, { world_lines_lower_1, world_line_table_1 + 3 },
    { world_lines_upper_2, world_line_table_2 }, { world_lines_lower_2, world_line_table_2 + 3 },
    { world_lines_upper_3, world_line_table_3 }, { world_lines_lower_3, world_line_table_3 + 3 },
    { world_lines_upper_4, world_line_table_4 }, { world_lines_lower_4, world_line_table_4 + 3 },
    { world_lines_upper_5, world_line_table_5 }, { world_lines_lower_5, world_line_table_5 + 3 }
};

/* DMA channel 0: `length` bytes of low work RAM to one register, a byte at a time. */
static void send_bytes(u8 reg, u16 source, u16 length)
{
    wr8(BBAD0, reg);
    wr16(A1T0L, source);
    wr8(A1B0, 0);
    wr16(DAS0L, length);
    wr8(MDMAEN, 1);
}

static void send_registers(void)
{
    u32 i;
    u16 word;
    u8 part;

    wr8(BGMODE, rd8(world_object_y_speed_fraction));
    wr8(MOSAIC, rd8(world_mosaic));
    for (i = 0; i < sizeof pair_copies / sizeof pair_copies[0]; i++) {
        wr8(pair_copies[i].reg, rd8(pair_copies[i].copy));
    }
    for (i = 0; i < sizeof single_copies / sizeof single_copies[0]; i++) {
        wr8(single_copies[i].reg, rd8(single_copies[i].copy));
    }
    part = rd8(world_fixed_blue);
    wr8(COLDATA, part | 0x80);      /* blue */
    part = rd8(world_fixed_green);
    wr8(COLDATA, part | 0x40);      /* green */
    part = rd8(world_fixed_red);
    wr8(COLDATA, part | 0x20);      /* red */

    for (i = 0; i < sizeof line_table_copies / sizeof line_table_copies[0]; i++) {
        wr16(line_table_copies[i].reg, rd16(line_table_copies[i].copy));
    }
    word = rd16(world_wave_list);
    wr16(world_line_value_entries, word);
    wr16(world_line_value_entries + 3, word);
    wr16(world_line_value_entries + 6, word);
    wr16(world_line_value_entries + 9, word);
}

/*
 * @routine C2:015E WorldVerticalBlank
 * WHAT IT DOES: The world map's vertical blank interrupt. It sends the last frame's
 * picture and then does the whole work of the next one: objects, scripts and sprites.
 * HOW: Only if the main program or the last interrupt has marked a frame as ready. With
 * the screen off, the 128 sprites go out, then the palette if it changed, the copies of
 * the registers and the waiting strips of the map. The clock and the pad are read by the
 * menus' routine. After the screen is on again the sprite list is emptied, every object
 * runs once, and the sprites they asked for are laid out. A frame that takes too long is
 * not marked ready, so the next interrupt leaves at once.
 * WAITS: no.
 * Entry: y as the interrupted program had it; it only goes on to the menus' routine, which
 * reads it. Exit: nothing changed for the interrupted program.
 */
void WorldVerticalBlank(u8 y)
{
    u8 level, fade;

    (void)rd8(RDNMI);
    inc8(world_frame_count);
    if (!(rd8(world_picture_flags) & PICTURE_READY)) {
        return;
    }
    wr8(INIDISP, 0x80);
    wr8(HDMAEN, 0);
    wr16(OAMADDL, 0);
    wr8(DMAP0, 0);
    send_bytes(LO(OAMDATA), PTR(sprite_table), 0x0220);
    if (rd8(world_picture_flags) & PICTURE_COLOURS) {
        wr8(CGADD, 0);
        wr8(DMAP0, 0);
        send_bytes(LO(CGDATA), PTR(world_colours), 0x0200);
    }
    wr8(world_picture_flags, 0);
    send_registers();
    WorldSendTransfers();
    MenuReadPadEntry(y);
    level = rd8(world_object_x_speed);
    fade = rd8(world_screen_blank);
    wr8(INIDISP, level | fade);
    wr8(HDMAEN, rd8(world_line_channels));
    WorldFreeSprites();
    wr16(world_sprites_used, 0);
    WorldClearSprites();
    WorldRunObjects();
    WorldLayOutSprites();
    set8(world_picture_flags, PICTURE_READY);
}

/*
 * @routine C2:0345 WorldTimerInterrupt
 * WHAT IT DOES: The world map's timer interrupt: nothing. The world map does not use it.
 * HOW: Returns from the interrupt.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTimerInterrupt(void)
{
}

/*
 * @routine C2:0346 WorldWaitFrame
 * WHAT IT DOES: Waits until the next vertical blank has been.
 * HOW: Watches the counter that every interrupt adds 1 to.
 * WAITS: for the vertical blank interrupt.
 * Entry: nothing. Exit: nothing.
 */
void WorldWaitFrame(void)
{
    u8 frame = rd8(world_frame_count);

    while (rd8(world_frame_count) == frame) { }
}

/*
 * @routine C2:034D WorldClearSprites
 * WHAT IT DOES: Empties the sprite list before a frame's sprites are laid out.
 * HOW: Moves all 128 sprites to line $E0, below the picture, and clears the 32 bytes that
 * hold their sizes and ninth place bits. The loop is unrolled by 32 in the original: eight
 * neighbours in each quarter of the list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldClearSprites(void)
{
    enum { BELOW_THE_PICTURE = 0xE0 };
    int group, quarter, sprite, word;

    for (group = 0x60; group >= 0; group -= 0x20) {
        for (quarter = 0; quarter < 4; quarter++) {
            for (sprite = 0; sprite < 8; sprite++) {
                wr8(sprite_table + 1 + 0x80 * quarter + 4 * sprite + group, BELOW_THE_PICTURE);
            }
        }
    }
    for (word = 0; word < 16; word++) {
        wr16(sprite_high_table + 2 * word, 0);
    }
}

/*
 * @routine C2:03EF WorldClearTransfers
 * WHAT IT DOES: Forgets all waiting transfers to video memory.
 * HOW: The list, its length and its lock are cleared, from the end to the start, and the
 * buffer for the strips begins anew.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldClearTransfers(void)
{
    int i;

    wr8(world_transfers_being_listed, 0);
    wr8(world_transfers_end, 0);
    wr16(world_strip_pointer, STRIP_BUFFER);
    wr8(world_strip_pointer_bank, STRIP_BUFFER_BANK);
    for (i = TRANSFERS_SIZE - 1; i >= 0; i--) {
        wr8(DP(world_transfers, i), 0);
    }
}

/*
 * @routine C2:0405 WorldSendTransfers
 * WHAT IT DOES: Sends the waiting pieces of tiles and map to video memory.
 * HOW: Nothing is sent while a routine is adding to the list (the lock at $5E), or when it
 * is empty. Each entry is one DMA of words. Then the list and the strip buffer are empty.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: nothing.
 */
void WorldSendTransfers(void)
{
    u8 entry = 0;

    if (rd8(world_transfers_being_listed) != 0) {
        return;
    }
    if (rd8(world_transfers_end) == 0) {
        return;
    }
    do {
        wr16(A1T0L, rd16(DP(world_transfers, entry)));
        wr16(VMADDL, rd16(DP(world_transfers + 3, entry)));
        wr16(DAS0L, rd16(DP(world_transfers + 5, entry)));
        wr8(A1B0, rd8(DP(world_transfers + 2, entry)));
        wr8(VMAIN, rd8(DP(world_transfers + 7, entry)));
        wr8(BBAD0, LO(VMDATAL));
        wr8(DMAP0, 1);
        wr8(MDMAEN, 1);
        entry = (u8)(entry + TRANSFER_SIZE);
    } while (entry != rd8(world_transfers_end));
    wr8(world_transfers_end, 0);
    wr16(world_strip_pointer, STRIP_BUFFER);
    wr8(world_strip_pointer_bank, STRIP_BUFFER_BANK);
}

/*
 * @routine C2:0454 WorldWaitFrames
 * WHAT IT DOES: Waits a number of frames, and keeps the sound going meanwhile.
 * HOW: After each vertical blank a sound command that is waiting is handed to the sound
 * program's loader; $FF at $1BEC tells the interrupt's routines to leave it alone while it
 * is on its way.
 * WAITS: for the vertical blank, x times.
 * Entry: x, the frames, at least 1. Exit: nothing.
 */
void WorldWaitFrames(u16 x)
{
    u16 frames = x;

    do {
        WorldWaitFrame();
        if (rd8(world_sound_waiting) != 0) {
            wr8(world_sound_waiting, 0xFF);
            SoundDoorRequest();
            wr8(world_sound_waiting, 0);
        }
        frames--;
    } while (frames != 0);
}

/*
 * @routine C2:046E WorldLoopWaitFrame
 * WHAT IT DOES: The main loops' wait for the next frame.
 * HOW: A jump to the wait itself.
 * WAITS: for the vertical blank interrupt.
 * Entry: nothing. Exit: nothing.
 */
void WorldLoopWaitFrame(void)
{
    WorldWaitFrame();
}
