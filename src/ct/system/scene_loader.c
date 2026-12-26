/* The way into the packed scene program and the entry jumps other banks use to reach the services of this
   one. */
#include "ct.h"

enum {
    JUMP_LONG = 0x5C,           /* the opcode of a jump to any bank */
    SERVICE_BANK = 0xC3,
    LINE_IRQ_AT = VER(0x0529, 0x056A),
    FRAME_NMI_AT = VER(0x0548, 0x0589),
    KEEP_PICTURE = 0x80,        /* the scene's number, bit 7: the picture stays while the program is unpacked
                                   */
    LAST_LINE_SHOWN = 0x00D3,
    IN_HBLANK = 0x40,
    PROGRAM_AT = 0x3000         /* where in work RAM the program runs */
};

/*
 * @routine C3:0000 SystemSceneStartEntry
 * WHAT IT DOES: The door through which the field starts one of the scenes (race, title pictures, endings).
 * HOW: A jump to the loader below.
 * WAITS: no; it never comes back.
 * Entry: scene the scene's number with its flags. Exit: none.
 */
void SystemSceneStartEntry(u8 scene)
{
    SystemSceneStart(scene);
}

/*
 * @routine C3:0002 SystemUnpackDataEntry
 * WHAT IT DOES: The door to the unpacker for every other bank.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the packed data's address and the place it goes to, in the unpacker's own places. Exit: its length
 * there.
 */
void SystemUnpackDataEntry(void)
{
    SystemUnpackData();
}

/*
 * @routine C3:0008 SystemCircleWindowEntry
 * WHAT IT DOES: The door to the routine that draws a round window.
 * HOW: A jump.
 * WAITS: no.
 * Entry: shape which halves to draw and how. Exit: nothing.
 */
void SystemCircleWindowEntry(u8 shape)
{
    SystemCircleWindow(shape);
}

/*
 * @routine C3:000E SystemWindowWipeEntry
 * WHAT IT DOES: The door to the ragged wipe of a window's edge.
 * HOW: A jump.
 * WAITS: no.
 * Entry: noise any number; it stirs the random numbers. Exit: nothing.
 */
void SystemWindowWipeEntry(u8 noise)
{
    SystemWindowWipe(noise);
}

/*
 * @routine C3:0011 SystemFourCornerWindowEntry
 * WHAT IT DOES: The door to the routine that draws a window with four free corners.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the corners in the routine's places. Exit: nothing.
 */
void SystemFourCornerWindowEntry(void)
{
    SystemFourCornerWindow();
}

/*
 * @routine C3:0014 SystemSceneStart
 * WHAT IT DOES: Unpacks the scene program into work RAM and starts it with the scene asked for.
 * HOW: The two interrupt jumps in low work RAM are pointed at small handlers of this bank first. If the
 * scene's bit 7 is set, the picture on the screen is kept while the unpacking goes on: the frame interrupt
 * turns the light on and a line interrupt near the bottom turns it off, so that the picture stands and
 * nothing below it shows. The packed program's address is the second entry of the table of packed data.
 * WAITS: no; it never comes back.
 * Entry: scene the scene's number, with bit 7 keep the picture. Exit: none.
 */
void SystemSceneStart(u8 scene)
{
    wr8(blank_interrupt_jump, JUMP_LONG);
    wr8(line_interrupt_jump, JUMP_LONG);
    wr16(line_interrupt_jump + 1, LINE_IRQ_AT);
    wr16(blank_interrupt_jump + 1, FRAME_NMI_AT);
    wr8(blank_interrupt_jump + 3, SERVICE_BANK);
    wr8(line_interrupt_jump + 3, SERVICE_BANK);
    wr8(NMITIMEN, 0x01);
    wr8(scene_number, scene);
    if (scene & KEEP_PICTURE) {
        wr8(INIDISP, 0x0F);
        wr8(HDMAEN, 0);
        wr8(NMITIMEN, 0xA1);
        wr16(VTIMEL, LAST_LINE_SHOWN);
        (void)rd8(TIMEUP);
    }
    wr16(unpack_source, rd16(scene_data_table + 3));
    wr16(unpack_target, PROGRAM_AT);
    wr8(unpack_target_bank, 0);
    wr8(unpack_source_bank, SERVICE_BANK);
    SystemUnpackData();
    SceneRun();
}

/*
 * @routine C3:0529 SystemLoaderLineIrq
 * WHAT IT DOES: While a scene is being unpacked, turns the light off below the picture that was left
 * standing.
 * HOW: The line interrupt. It lets a horizontal blank that is under way end and takes the next, so that the
 * light goes off between two lines.
 * WAITS: the next horizontal blank.
 * Entry: nothing. Exit: nothing.
 */
void SystemLoaderLineIrq(void)
{
    (void)rd8(TIMEUP);
    while (rd8(HVBJOY) & IN_HBLANK) {
    }
    while ((rd8(HVBJOY) & IN_HBLANK) == 0) {
    }
    wr8(INIDISP, 0x80);
}

/*
 * @routine C3:0548 SystemLoaderNmi
 * WHAT IT DOES: While a scene is being unpacked, turns the light on again for the next frame of the picture
 * that was left standing.
 * HOW: The frame interrupt: it answers it and sets full light.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SystemLoaderNmi(void)
{
    (void)rd8(RDNMI);
    wr8(INIDISP, 0x0F);
}
