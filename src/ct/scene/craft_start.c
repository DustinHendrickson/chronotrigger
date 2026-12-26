/* The craft scene, number 6: a craft that flies over a ground scrolled line by line. Here are the start of
   its two pictures and the lists of tasks its scripts switch between. */
#include "ct.h"

enum {
    MAP_BUILDER = VER(0xB574, 0xB48C),          /* where the scaled picture's copy routine is written to */
    SCRIPT_OF_THE_GROUND = VER(0x7C73, 0x7C03),
    SCRIPT_OF_THE_CRAFT = VER(0x7CF3, 0x7C83),
    CRAFT_MOTION = VER(0x84F6, 0x8486),         /* the craft's moving parts, in the order they are shown */
    LINE_CHANNELS_GROUND = VER(0x7B9C, 0x7B2C),
    LINE_CHANNELS_SKY = VER(0x7BB6, 0x7B46),
    TASKS_GROUND = VER(0x7EC7, 0x7E57),
    TASKS_SKY = VER(0x7EDC, 0x7E6C),
    BANK_WRAM_LOW = 0x7E,
    BANK_WRAM_HIGH = 0x7F
};

/* Three neighbouring tiles of the map's low bytes. */
static void put_three_tiles(u16 place, u8 tile)
{
    wr16(VMADDL, place);
    wr8(VMDATAL, tile);
    wr8(VMDATAL, (u8)(tile + 1));
    wr8(VMDATAL, (u8)(tile + 2));
}

/*
 * @routine 7E:78DD SceneCraftStart
 * WHAT IT DOES: Sets up the craft scene: its tiles, maps and colors, the copy routine for the scaled picture
 * of the craft, the scripts of its two objects, and the first picture of the craft.
 * HOW: The mode 7 tiles are sent as bytes into the high halves of video memory's words and the map into the
 * low halves. The copy routine is written into work RAM instruction by instruction. The main loop gets the
 * routine that scales the craft; both it and the one that puts the craft's sprites are run once here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneCraftStart(void)
{
    struct r_a8_y16_c left;
    u16 behind;
    u8 row;

    wr16(VMADDL, 0x2000);
    wr8(VMAIN, 0x80);
    SceneUnpackToHighRam();
    SceneUnpack(VER(0x0066, 0x0069));
    wr8(scene_scratch, 0x00);
    wr8(scene_scratch + 2, 0x19);
    SceneSendUnpacked();
    SceneUnpack(VER(0x0069, 0x006C));
    SceneDoubleTiles(0x0000);
    wr16(VMADDL, 0x0000);
    wr8(VMAIN, 0);
    wr8(scene_scratch, 0);
    wr8(scene_scratch + 2, 0x18);
    wr16(scene_scratch + 4, 0x2200);
    wr8(scene_scratch + 6, BANK_WRAM_HIGH);
    wr16(scene_scratch + 8, 0x2000);
    SceneSendGiven();
    SceneSendGiven();
    wr8(unpack_target_high + 1, BANK_WRAM_LOW);
    wr16(unpack_target, 0x2020);
    SceneUnpack(VER(0x006C, 0x006F));
    move_up(screen_palettes + 320, screen_palettes + 160, 0x40);
    wr16(scene_scratch, 0x0020);
    SceneCopyPiece(VER(0x006F, 0x0072), PTR(screen_palettes + 384), 0x0000);
    wr16(screen_palettes, 0x6F69);
    SceneCopyColours();
    FieldClearPaletteSlotsEntry();
    SceneCraftMakeTables();
    wr8(unpack_target_high + 1, BANK_WRAM_HIGH);
    wr16(unpack_target, 0x0A00);
    SceneUnpack(VER(0x0078, 0x007B));
    wr8(WMADDH, BANK_WRAM_LOW);
    wr16(WMADDL, MAP_BUILDER);
    SceneWriteCopyRoutine(0x0C00, 0x0200);
    wr16(object_a_script, SCRIPT_OF_THE_GROUND);
    left = SceneObjectA(0x0010);
    wr16(object_b_script, SCRIPT_OF_THE_CRAFT);
    wr16(main_loop_routine, at_SceneCraftScale);
    wr16(scene_work_46, 0x00A8);
    wr16(object_b_growing_or_flyer_angle, 0x00A8);
    inc16(scaler_picture_waits);
    behind = SceneCraftDrawScaled(left.c);
    /* the carry that is left: whether the last sprite's row ran over a byte */
    row = rd8(sprite_table + 1 + (u16)(behind - 4));
    SceneCraftScale(row < rd8(sprite_offset_y));
    wr8(TM, 0x13);
    wr8(TMW, 0x13);
    wr8(TS, 0x13);
    wr8(COLDATA, 0xE0);
    wr8(SETINI, 0x41);
    wr8(W12SEL, 0x22);
    wr8(WOBJSEL, 0x22);
    wr8(BG1SC, 0x60);
    wr8(BG12NBA, 0x04);
}

/*
 * @routine 7E:79F8 SceneCraftShowGround
 * WHAT IT DOES: Switches the craft scene to the ground seen in perspective: a mode 7 picture whose every line
 * has a scale of its own.
 * HOW: The builder of the lines' scales is set to go up two lines a step and gets the routine that gives its
 * start values. The task then ends itself.
 * WAITS: no; it runs in the vertical blank.
 * Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
 */
bool SceneCraftShowGround(u16 task)
{
    wr16(view_size, 0x00FF);
    wr16(view_scroll_y, 0x0000);
    wr16(view_centre_y, 0x0070);
    wr16(next_line_opcode, rd16(next_line_opcode_kept));
    wr16(scales_start_routine, at_SceneCraftGroundScales);
    wr8(BGMODE, 7);
    wr8(COLDATA, 0xE0);
    SceneSetLineTransfers(LINE_CHANNELS_GROUND);
    wr8(line_table_channels, 0x1F);
    SceneEndBlankTask(task);
    return true;
}

/*
 * @routine 7E:7A35 SceneCraftShowSky
 * WHAT IT DOES: Switches the craft scene to its first picture, the one the scene opens with: mode 1, the
 * first layer and the sprites.
 * HOW: The builder of the lines' scales gets the routine that works from both ends in turn, and the transfers
 * that go on line by line are set. The task then ends itself.
 * WAITS: no; it runs in the vertical blank.
 * Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
 */
bool SceneCraftShowSky(u16 task)
{
    wr16(scales_start_routine, at_SceneCraftSkyScales);
    wr16(view_size, 0x0080);
    wr8(COLDATA, 0xE0);
    wr8(TS, 0);
    wr8(TMW, 0);
    wr8(BGMODE, 1);
    wr8(TM, 0x11);
    SceneSetLineTransfers(LINE_CHANNELS_SKY);
    wr8(line_table_channels, 0x3F);
    SceneEndBlankTask(task);
    return true;
}

/*
 * @routine 7E:7A68 SceneCraftMakeTables
 * WHAT IT DOES: Makes the tables the craft scene works with, sends the rest of its tiles and lays out the map
 * of the second layer.
 * HOW: 224 bytes from the sine table (every third) give the curve the ground's scale follows down the screen.
 * Two runs of 32 bytes, one rising and one falling, are values for the color register. The map's rows
 * alternate: 16 tiles upwards, the same 16 mirrored backwards; the high bytes come from the picture that was
 * unpacked. Two rows of three tiles are put over it. At the end 2 KB of work RAM are filled with one value: a
 * transfer that reads the picture chip's product, which does not change meanwhile.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneCraftMakeTables(void)
{
    u16 at = 0;
    u8 value;

    wr16(scaler_end_or_whirl_x, 0x0A00);
    wr16(round_window_table, 0xE060);
    wr8(round_window_bank, BANK_WRAM_LOW);
    wr16(scene_work_4c, 1);
    wr16(scene_work_4e, CRAFT_MOTION);
    wr8(WMADDH, BANK_WRAM_LOW);
    wr16(WMADDL, 0xE260);
    wr8(scene_scratch + 4, 0xE0);
    do {
        wr8(scene_scratch, rd8(fine_sine_table + at) >> 1);
        wr8(WMDATA, (u8)(0xFF - rd8(scene_scratch)));
        at = (u16)(at + 3);
    } while (dec8(scene_scratch + 4) != 0);
    wr8(WMADDH, BANK_WRAM_LOW);
    wr16(WMADDL, 0xE000);
    value = 0xE0;
    for (u16 i = 0; i < 0x20; i++) {
        wr8(WMDATA, value++);
    }
    wr16(WMADDL, 0xE030);
    for (u16 i = 0; i < 0x20; i++) {
        wr8(WMDATA, value--);
    }
    SceneUnpackToHighRam();
    SceneUnpack(VER(0x0072, 0x0075));
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x4400);
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    SceneSendUnpacked();
    SceneUnpack(VER(0x007B, 0x007E));
    wr16(VMADDL, 0x5000);
    SceneSendUnpacked();
    SceneUnpack(VER(0x0075, 0x0078));
    wr16(VMADDL, 0x6000);
    wr16(WMADDL, 0x0200);
    wr8(scene_scratch, 0x90);
    for (u16 row = 0; row < 7; row++) {
        for (u16 i = 0; i < 16; i++) {
            wr8(VMDATAL, rd8(scene_scratch));
            wr8(VMDATAH, rd8(WMDATA));
            inc8(scene_scratch);
        }
        for (u16 i = 0; i < 16; i++) {
            dec8(scene_scratch);
            wr8(VMDATAL, rd8(scene_scratch));
            wr8(VMDATAH, rd8(WMDATA));
        }
        wr8(scene_scratch, (u8)(rd8(scene_scratch) + 0x10));
    }
    wr8(VMAIN, 0x00);
    put_three_tiles(0x6056, 0xB7);
    put_three_tiles(0x6076, 0xC7);
    wr8(A1B7, BANK_WRAM_HIGH);
    wr16(A1T7L, 0x0200);
    wr8(BBAD7, LO(MPYL));
    wr16(DAS7L, 0x0800);
    wr8(DMAP7, 0x80);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine 7E:7ED1 SceneCraftTasksGround
 * WHAT IT DOES: Sets the list of the tasks that run each frame while the ground is seen in perspective.
 * HOW: Clears the list, then copies five words over its start by going on into the routine for that.
 * WAITS: no.
 * Entry: nothing. Exit: the address behind what was copied.
 */
u16 SceneCraftTasksGround(void)
{
    SceneFrameTasksClear();
    return SceneFrameTasksCopy(5 * 2 - 1, TASKS_GROUND);
}

/*
 * @routine 7E:7EE8 SceneCraftTasksSky
 * WHAT IT DOES: Sets the list of the tasks that run each frame in the scene's first picture.
 * HOW: Clears the list, then copies six words over its start by going on into the routine for that.
 * WAITS: no.
 * Entry: nothing. Exit: the address behind what was copied.
 */
u16 SceneCraftTasksSky(void)
{
    SceneFrameTasksClear();
    return SceneFrameTasksCopy(6 * 2 - 1, TASKS_SKY);
}

/*
 * @routine 7E:7EF1 SceneFrameTasksCopy
 * WHAT IT DOES: Copies a list of frame tasks over the start of the one in use.
 * HOW: A block move.
 * WAITS: no.
 * Entry: last the number of bytes less one, from where they lie. Exit: the address behind what was copied.
 */
u16 SceneFrameTasksCopy(u16 last, u16 from)
{
    move_up(frame_tasks, AT(BANK_WRAM_LOW, from), (u32)last + 1);
    return (u16)(PTR(frame_tasks) + last + 1);
}

/*
 * @routine 7E:7EF8 SceneFrameTasksClear
 * WHAT IT DOES: Empties the list of the tasks that run each frame.
 * HOW: Copies 32 zero bytes from the ROM over it.
 * WAITS: no.
 * Entry: nothing. Exit: the address behind the list.
 */
u16 SceneFrameTasksClear(void)
{
    move_up(frame_tasks, object_tiles_bank_1, 0x20);
    return PTR(frame_tasks) + 0x20;
}

/*
 * @routine 7E:7F05 SceneVblankTasksClear
 * WHAT IT DOES: Empties the list of the tasks that run in the vertical blank.
 * HOW: Copies 16 zero bytes from the ROM over it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneVblankTasksClear(void)
{
    move_up(vblank_tasks, object_tiles_bank_1, 0x10);
}
