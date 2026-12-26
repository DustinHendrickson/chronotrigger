/* The start of the ending flight, scenes 10, 11, 14 and 15: the pictures, colors, scripts and registers it
   opens with, and the change to the second landscape. */
#include "ct.h"

enum {
    SCENE_LETTERED = 0x0A,                      /* the two scenes that show names */
    SCENE_NAMED = 0x0B,
    MAP_BUILDER = VER(0xB574, 0xB48C),          /* where the scaled picture's copy routine is written to */
    TASK_FLYER_UPLOAD = VER(0x9CE2, 0x9C72),
    COLORS_ONE = VER(0xC995, 0xC8AD),           /* three sets of 128 colors, behind the program */
    COLORS_TWO = VER(0xCA95, 0xC9AD),
    COLORS_THREE = VER(0xCB95, 0xCAAD),
    NAMES_TEXT = VER(0xA651, 0xA5E1),
    LINE_CHANNELS = VER(0x8FEA, 0x8F7A),
    FLYER_TILES = 0x0140                        /* the tiles of the flyer's four pictures */
};

/*
 * @routine 7E:8538 SceneFlightStart
 * WHAT IT DOES: Sets up the ending flight for the four scenes that use it: tiles and maps of the landscape,
 * tiles and colors of the flyer and of the letters, the scripts of the two objects, and the picture
 * registers.
 * HOW: The landscape's map comes in two halves, unpacked and sent one after the other. In scene 10 the
 * flyer's pictures are put together tile by tile: a list of 320 numbers says which of the unpacked tiles
 * comes next. Scenes 10 and 11 have scripts of their own and show names; 14 and 15 share a pair. Of the
 * colors in use the first 120 are to be made black by carrying a 0 on over them, but the 0 is written with
 * the wrong bank, and they all get the byte that is there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightStart(void)
{
    struct r_a16_y16 left;
    u16 first, second;
    u8 scene;

    wr8(VMAIN, 0x80);
    SceneUnpackToHighRam();
    wr16(VMADDL, 0x5000);
    SceneUnpack(VER(0x0063, 0x0066));
    SceneSendWidenedTiles(0x0080);
    wr8(text_attributes, 0x3F);
    wr8(WMADDH, 0x7E);
    wr16(WMADDL, MAP_BUILDER);
    SceneWriteCopyRoutine(0x0C00, 0x0200);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x0000);
    SceneUnpack(VER(0x007E, 0x0081));
    wr8(scene_scratch, 0x00);
    wr8(scene_scratch + 2, 0x19);
    SceneSendUnpacked();
    wr8(VMAIN, 0x00);
    wr16(VMADDL, 0x0000);
    SceneUnpack(VER(0x0081, 0x0084));
    SceneSpaceTiles();
    SceneUploadMode7Map();
    SceneUnpack(0x00D2);
    SceneSpaceTiles();
    SceneUploadMode7Map();
    SceneClearVideoLowBytes(0x1000);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x4000);
    SceneUnpack(VER(0x0087, 0x008A));
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    SceneSendUnpacked();
    if ((rd8(scene_number) & 0x0F) == SCENE_LETTERED) {
        u16 to = 0xD800;

        SceneUnpack(0x00BD);
        wr16(unpack_target, 0x2200);
        SceneUnpack(VER(0x00B4, 0x0090));
        wr16(WMADDL, 0x2200);
        wr16(flyer_tiles_left, FLYER_TILES);
        do {
            u16 tile = rd16(WMDATA) & 0xFF;

            move_up(AT(0x7F, to), AT(0x7F, (tile << 5) + 0x0200), 0x20);
            to = (u16)(to + 0x20);
        } while (dec16(flyer_tiles_left) != 0);
        wr16(A1T7L, 0xE000);
        wr16(DAS7L, 0x0800);
        wr16(VMADDL, 0x5C00);
        wr16(DMAP7, 0x1801);
        wr8(A1B7, 0x7F);
        wr8(MDMAEN, 0x80);
        SceneAddBlankTask(TASK_FLYER_UPLOAD);
    }
    wr8(unpack_target_high + 1, 0);
    wr16(scene_scratch, 0x0100);
    SceneCopyPiece(VER(0x0096, 0x009C), PTR(screen_palettes), 0x0000);
    SceneCopyPiece(VER(0x0099, 0x009F), COLORS_ONE, 0x0000);
    SceneCopyPiece(VER(0x009C, 0x00A2), COLORS_TWO, 0x0000);
    SceneCopyPiece(VER(0x009F, 0x00A5), COLORS_THREE, 0x0000);
    wr16(scene_scratch, 0x0040);
    SceneCopyPiece(VER(0x0090, 0x0096), PTR(screen_palettes + 256), 0x0000);
    SceneSetLetterColors();
    wr16(unpack_target, 0x2180);
    SceneUnpack(VER(0x008A, 0x008D));
    left = SceneCopyColours();
    wr8(AT(0x00, PTR(shown_palettes)), 0);      /* bank 0 has nothing there */
    move_up(shown_palettes + 1, shown_palettes, (u32)W(HI(left.a), 0xEE) + 1);
    first = VER(0x9613, 0x95A3);
    second = VER(0x970F, 0x969F);
    scene = rd8(scene_number) & 0x0F;
    if (scene == SCENE_LETTERED) {
        wr16(race_points_or_text_place, NAMES_TEXT);
        first = VER(0x90CF, 0x905F);
        second = VER(0x9341, 0x92D1);
    } else if (scene == SCENE_NAMED) {
        wr16(race_points_or_text_place, NAMES_TEXT);
        first = VER(0x9450, 0x93E0);
        second = VER(0x97A6, 0x9736);
    }
    wr16(object_a_script, first);
    wr16(object_b_script, second);
    SceneObjectA(second);
    wr16(scales_start_routine, at_SceneFlightScales);
    FieldClearPaletteSlotsEntry();
    wr16(names_frames_left, 0x0001);
    wr16(names_pause, 0x0040);
    wr16(names_time, 0x0140);
    wr8(reset_by_buttons_off, 1);
    SceneCompanionStart();
    SceneSetLineTransfers(LINE_CHANNELS);
    wr8(line_table_channels, 0x1F);
    wr16(scene_fade_frames, 0x0101);
    wr8(M7SEL, 0xC0);
    wr8(BGMODE, 7);
    wr8(WOBJSEL, 0x03);
    wr8(TMW, 0x11);
    wr16(TM, 0x1001);
    wr16(CGWSEL, 0x0502);
    wr8(BG1SC, 0x70);
    wr8(BG2SC, 0x74);
    wr8(BG12NBA, 0x66);
}

/*
 * @routine 7E:8752 SceneUploadMode7Map
 * WHAT IT DOES: Sends 8 KB of an unpacked mode 7 map to video memory.
 * HOW: Bytes into the low halves of the words, on from where video memory's address stands.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneUploadMode7Map(void)
{
    wr8(VMAIN, 0);
    wr16(DMAP7, 0x1800);
    wr16(A1T7L, 0x2200);
    wr8(A1B7, 0x7F);
    wr16(DAS7L, 0x2000);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine 7E:8772 SceneSetLetterColors
 * WHAT IT DOES: Sets the three colors of the letters made of sprites, light to dark, and a black background.
 * HOW: Writes them into the colors the fades lead to.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneSetLetterColors(void)
{
    wr16(text_colour_kept, 0x77BD);
    wr16(screen_palettes + 484, 0x4631);
    wr16(screen_palettes + 486, 0x1CE7);
    wr16(screen_palettes, 0x0000);
}

/*
 * @routine 7E:8790 SceneFlightLoadLandscape
 * WHAT IT DOES: Puts the landscape of the ending flight's other part into video memory, then the flyer's
 * picture for scaling.
 * HOW: The main loop gets the routine that scales the flyer, the transfers of the lines are stopped, and the
 * map is unpacked and sent twice, to fill the whole of it. Goes on into the routine for the flyer's picture.
 * WAITS: no.
 * Entry: page the direct page of the object whose script asks. Exit: the Y register as the last copy left it.
 */
u16 SceneFlightLoadLandscape(u16 page)
{
    wr16(main_loop_routine, at_SceneFlyerScale);
    wr8(HDMAEN, LO(page));
    SceneCopyColours();
    wr8(split_mode_lines, 5);
    SceneUnpackToHighRam();
    SceneUnpack(VER(0x0084, 0x0087));
    SceneDoubleTiles(page);
    wr8(VMAIN, LO(page));
    wr8(VMADDL, LO(page));
    wr8(VMADDH, LO(page));
    wr8(M7SEL, LO(page));
    SceneUploadMode7Map();
    SceneUploadMode7Map();
    return SceneFlightUnpackFlyer(page);
}

/*
 * @routine 7E:87CC SceneFlightLoadFlyer
 * WHAT IT DOES: Gets the flyer's picture ready for scaling, with the landscape left as it is.
 * HOW: The main loop gets the routine that scales the flyer and the transfers of the lines are stopped. Goes
 * on into the routine for the picture.
 * WAITS: no.
 * Entry: page the direct page of the object whose script asks. Exit: the Y register as the last copy left it.
 */
u16 SceneFlightLoadFlyer(u16 page)
{
    wr16(main_loop_routine, at_SceneFlyerScale);
    wr8(HDMAEN, LO(page));
    return SceneFlightUnpackFlyer(page);
}

/*
 * @routine 7E:87DD SceneFlightUnpackFlyer
 * WHAT IT DOES: Unpacks the flyer's picture, makes from it the mirrored set of tiles the scaling routine
 * reads, and sets the flyer's colors.
 * HOW: Fifteen rows of tiles, from the last to the first; each takes two calls of the routine that writes a
 * row the other way round. The colors go to two places, since the flyer is drawn with two sets.
 * WAITS: no.
 * Entry: page the direct page of the object whose script asks. Exit: the Y register as the last copy left it.
 */
u16 SceneFlightUnpackFlyer(u16 page)
{
    u16 at;

    SceneUnpackToHighRam();
    wr16(unpack_target, 0x0A00);
    SceneUnpack(0x00D8);
    wr16(scene_unpack_buffer, 0x0020);
    wr8(WMADDH, 1);
    wr16(WMADDL, 0x5600);
    wr16(mirror_blocks_or_row_place, 0x4E00);
    wr16(mirror_rows_left, 0x000F);
    do {
        at = rd16(mirror_blocks_or_row_place);
        at = SceneRaceMirrorLines(at);
        SceneRaceMirrorLines(at);
        wr16(mirror_blocks_or_row_place, (u16)(rd16(mirror_blocks_or_row_place) - 0x0400));
    } while (dec8(mirror_rows_left) != 0);
    wr16(scaler_end_or_whirl_x, 0x0A00);
    wr8(unpack_target_high + 1, 0);
    wr16(AT(0x00, page + 0xF0), 0x0020);
    SceneCopyPiece(VER(0x00A5, 0x00AB), PTR(screen_palettes + 256), page);
    at = SceneCopyPiece(VER(0x00A5, 0x00AB), 0x2300, page);
    SceneFlightPartDone();
    return at;
}
