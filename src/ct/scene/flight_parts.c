/* The parts of the ending flight: the routines its scripts call to change from one part to the next, with the
   screen dark and the lists of tasks emptied, and the switches made in the vertical blank. */
#include "ct.h"

enum {
    LANDSCAPE_LINES = VER(0x9003, 0x8F93),      /* the transfers that go on line by line, part by part */
    HORIZON_LINES = VER(0x900E, 0x8F9E),
    LIGHT_LINES = VER(0x9029, 0x8FB9),
    SCRIPT_LAST_PART = VER(0x9315, 0x92A5),
    SCENE_WITHOUT_ROLL = 0x0F,
    SCREEN_OFF = 0x80,
    HORIZON_MOST = 0x00E0
};

/* What nearly every part begins with: the tasks, the line transfers and the screen are off. */
static void empty_task_lists(void)
{
    SceneFrameTasksClear();
    SceneVblankTasksClear();
}

/*
 * @routine 7E:89ED SceneUnpackToHighRam
 * WHAT IT DOES: Sets the place pictures are unpacked to back to the usual one, $0200 in the high half of work
 * RAM.
 * HOW: Two words that lie over each other by a byte.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneUnpackToHighRam(void)
{
    wr16(unpack_target_high, 0x7F00);
    wr16(unpack_target, 0x0200);
}

/*
 * @routine 7E:8A01 SceneFlightPartGround
 * WHAT IT DOES: Changes the ending flight to its part over the open ground: loads that part's tiles, maps and
 * colors.
 * HOW: Empties the task lists and turns the screen off, unpacks and sends the tiles of the two layers and the
 * maps, clears the rest of each map, then sets the picture registers and the line transfers.
 * WAITS: no.
 * Entry: nothing. Exit: the Y register as the setting of the line transfers left it.
 */
u16 SceneFlightPartGround(void)
{
    u16 y;

    empty_task_lists();
    wr8(INIDISP, SCREEN_OFF);
    wr8(HDMAEN, 0);
    wr8(VMAIN, 0x80);
    SceneUnpackToHighRam();
    wr16(VMADDL, 0x6000);
    SceneUnpack(0x00C6);
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    SceneSendUnpacked();
    wr16(VMADDL, 0x7000);
    SceneUnpack(0x00C9);
    SceneSendUnpacked();
    SceneClearVideo(0x0700, 0x1809);
    wr16(VMADDL, 0x7400);
    SceneUnpack(0x00CC);
    SceneSendUnpacked();
    SceneClearVideo(0x0680, 0x1809);
    wr16(VMADDL, 0x0000);
    SceneUnpack(0x00B7);
    SceneSendPointsSpread(rd16(unpacked_size));
    wr16(VMADDL, 0x0000);
    SceneUnpack(0x00BA);
    SceneSpaceTiles();
    wr8(VMAIN, 0);
    wr8(DMAP7, 0);
    wr8(BBAD7, 0x18);
    wr16(A1T7L, 0x2200);
    wr8(A1B7, 0x7F);
    wr16(DAS7L, 0x2000);
    wr8(MDMAEN, 0x80);
    wr8(unpack_target_high + 1, 0);
    wr16(scene_scratch, 0x0060);
    SceneCopyPiece(VER(0x0093, 0x0099), PTR(screen_palettes), 0x0000);
    SceneCopyColours();
    SceneSendColours();
    y = SceneSetLineTransfers(LANDSCAPE_LINES);
    wr8(line_table_channels, 0x01);
    wr8(M7SEL, 0x80);
    wr8(BGMODE, 7);
    wr16(TMW, 0x0111);
    wr16(TM, 0x1011);
    wr8(CGADSUB, 0x21);
    SceneFlightPartDone();
    return y;
}

/*
 * @routine 7E:8AF0 SceneFlightPartDone
 * WHAT IT DOES: Ends a change of parts.
 * HOW: Takes back the data bank and the direct page the change had put aside, and returns for it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightPartDone(void)
{
}

/*
 * @routine 7E:8AF5 SceneFlightPartHorizon
 * WHAT IT DOES: Changes the ending flight to the part where the ground rises and sinks behind a horizon.
 * HOW: Keeps the pictures that are there. Sets other line transfers, a horizon at line 100 in all their
 * tables, and the second layer to begin above the screen.
 * WAITS: no.
 * Entry: nothing. Exit: the Y register as the setting of the line transfers left it.
 */
u16 SceneFlightPartHorizon(void)
{
    u16 y;

    empty_task_lists();
    wr8(INIDISP, SCREEN_OFF);
    wr8(HDMAEN, 0);
    y = SceneSetLineTransfers(HORIZON_LINES);
    wr8(line_table_channels, 0x0F);
    wr16(TM, 0x1013);
    wr8(WOBJSEL, 0);
    wr8(horizon_table_3_upper, 0x64);
    wr8(horizon_table_3_lower, 0x64);
    wr8(horizon_table_2_upper, 0x64);
    wr8(horizon_table_2_lower, 0x64);
    wr8(horizon_table_5_upper, 0x64);
    wr8(horizon_table_5_lower, 0x64);
    wr8(line_scroll_ground_y, 0x70);
    wr8(BG2VOFS, 0x70);
    wr8(line_scroll_ground_y + 1, 0xFF);
    wr8(BG2VOFS, 0xFF);
    SceneFlightPartDone();
    return y;
}

/*
 * @routine 7E:8B52 SceneFlightShowHorizon
 * WHAT IT DOES: Moves the horizon with the way the flight looks up or down.
 * HOW: The object's angle, at most 224, is the line of the horizon; a line table counts at most 127 lines at
 * once, so it goes in as two halves. The second layer and the ground scroll against it.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightShowHorizon(void)
{
    u16 line = rd16(view_angle), scroll;
    u8 half, rest;
    bool carry = false;

    if (!((u16)(line - HORIZON_MOST) & 0x8000)) {
        line = HORIZON_MOST;
    }
    half = LO(line) >> 1;
    wr8(horizon_table_3_upper, half);
    wr8(horizon_table_3_lower, half);
    wr8(horizon_table_2_upper, half);
    rest = (u8)(half + (line & 1));
    wr8(horizon_table_2_lower, rest);
    wr8(horizon_table_5_upper, rest);
    wr8(horizon_table_5_lower, rest);
    scroll = add16(rd16(view_angle), 0x0031, &carry);
    scroll = (u16)-scroll;
    wr16(line_scroll_ground_y, scroll);
    wr8(BG2VOFS, LO(scroll + 0x20 + carry));
    wr8(BG2VOFS, rd8(line_scroll_ground_y + 1));
    wr16(rival_request_or_sky_scroll_y, (u16)(0x0080 - rd16(view_angle)));
    wr16(line_scroll_sky_x, 0xFF50);
}

/*
 * @routine 7E:8BAF SceneFlightPartStars
 * WHAT IT DOES: Changes the ending flight to its part among the stars.
 * HOW: Scatters the stars at random, unpacks and sends their tiles, and loads their colors.
 * WAITS: no.
 * Entry: carry goes into the first random number. Exit: the Y register as the copy of the colors left it.
 */
u16 SceneFlightPartStars(bool carry)
{
    struct r_a16_y16 left;

    empty_task_lists();
    wr8(HDMAEN, 0);
    wr8(line_table_channels, 0);
    wr8(INIDISP, SCREEN_OFF);
    SceneStarsScatter(0x80, carry);
    SceneUnpackToHighRam();
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    wr16(VMADDL, 0x4600);
    SceneUnpack(0x0033);
    SceneSendUnpacked();
    wr16(unpack_target_high, 0x0000);
    wr16(scene_scratch, 0x0020);
    SceneCopyPiece(0x0039, PTR(screen_palettes + 288), 0x0000);
    left = SceneCopyColours();
    SceneFlightPartDone();
    return left.y;
}

/*
 * @routine 7E:8C05 SceneClearSpriteSizes
 * WHAT IT DOES: Clears the sizes and the ninth column bits of all sprites, for the next picture.
 * HOW: Copies 32 zero bytes from the ROM over the last part of the sprite list.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneClearSpriteSizes(void)
{
    move_up(sprite_high_table, object_tiles_bank_1, 0x20);
}

/*
 * @routine 7E:8C14 SceneFlightPartTurning
 * WHAT IT DOES: Changes the ending flight to its part with the one large turning picture.
 * HOW: Unpacks and sends the tiles. The map is laid out by a routine shared with another scene; which routine
 * puts a row and how far the numbers go on is written into it first. Then the letters' tiles, the colors and
 * the picture registers follow.
 * WAITS: no.
 * Entry: nothing. Exit: the Y register as the copy of the colors left it.
 */
u16 SceneFlightPartTurning(void)
{
    struct r_a16_y16 left;

    empty_task_lists();
    wr8(HDMAEN, 0);
    wr8(line_table_channels, 0);
    wr8(INIDISP, SCREEN_OFF);
    wr8(M7SEL, 0x80);
    SceneUnpackToHighRam();
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    wr8(VMAIN, 0x80);
    SceneUnpack(0x00CF);
    wr16(VMADDL, 0x6000);
    SceneSendUnpacked();
    wr16(VMADDL, 0x0000);
    wr8(VER(dot_tile_routine, dot_tile_routine_jp), LO(at_SceneDotTile256));
    wr8(VER(dot_tile_routine + 1, dot_tile_routine_jp + 1), HI(at_SceneDotTile256));
    wr8(VER(dot_tile_step, dot_tile_step_jp), 0x30);
    SceneSendDotTiles(0x00A4);
    SceneUnpack(VER(0x00B1, 0x0054));
    wr16(VMADDL, 0x4400);
    SceneSendTilesAndMap();
    wr8(unpack_target_high + 1, 0);
    wr16(unpack_target, 0x2020);
    SceneUnpack(VER(0x0054, 0x0057));
    SceneSetTextColors();
    left = SceneCopyColours();
    SceneSendColours();
    wr16(TM, 0x1001);
    wr16(TMW, 0x0000);
    wr8(BGMODE, 7);
    SceneFlightPartDone();
    return left.y;
}

/*
 * @routine 7E:8CB2 SceneSetTextColors
 * WHAT IT DOES: Sets the first four colors for the text of the staff roll: black and three from light to
 * dark.
 * HOW: Writes them into the colors the fades lead to.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneSetTextColors(void)
{
    wr16(screen_palettes, 0x0000);
    wr16(screen_palettes + 2, 0x77BD);
    wr16(screen_palettes + 4, 0x4631);
    wr16(screen_palettes + 6, 0x1CE7);
}

/*
 * @routine 7E:8CD0 SceneFlightPartRoll
 * WHAT IT DOES: Gets the ending flight's staff roll ready: its letters and pictures are unpacked and the map
 * for the picture behind it is made. Scene 15 has no roll: its script goes to the last part instead.
 * HOW: The pictures stay in work RAM for the uploads that follow, one a frame. The map repeats a square of 4
 * by 4 tiles over all its 32 by 32 places.
 * WAITS: no.
 * Entry: nothing. Exit: the address behind the cleared task list, or 0 when the map was made.
 */
u16 SceneFlightPartRoll(void)
{
    u16 cleared = SceneFrameTasksClear();

    wr8(HDMAEN, 0);
    if ((rd8(scene_number) & 0x0F) == SCENE_WITHOUT_ROLL) {
        wr16(object_a_script, SCRIPT_LAST_PART);
        SceneFlightPartDone();
        return cleared;
    }
    SceneUnpackToHighRam();
    SceneUnpack(VER(0x00AE, 0x00B4));
    wr16(unpack_target, 0x0400);
    SceneUnpack(VER(0x008D, 0x0093));
    wr16(unpack_target, 0x0F00);
    SceneUnpack(0x00C0);
    wr16(WMADDL, 0x1000);
    wr8(scene_scratch, 8);
    do {
        for (u16 row = 0; row != 0x10; row = (u16)(row + 4)) {
            wr8(scene_scratch + 2, 8);
            do {
                for (u16 i = 0; i < 4; i++) {
                    wr8(WMDATA, (u8)(row + i));
                    wr16(WMDATA - 1, 0x0000);
                }
            } while (dec8(scene_scratch + 2) != 0);
        }
    } while (dec8(scene_scratch) != 0);
    SceneFlightPartDone();
    return 0;
}

/*
 * @routine 7E:8DF3 SceneFlightPartLight
 * WHAT IT DOES: Gets the ending flight's last part ready, where a light opens over the picture.
 * HOW: Loads two sets of colors, makes one more set black, and puts the corners of the light at the right end
 * of the screen, all in the same row.
 * WAITS: no.
 * Entry: page the direct page of the object whose script asks. Exit: the address behind the black colors.
 */
u16 SceneFlightPartLight(u16 page)
{
    wr16(unpack_target_high, 0x0000);
    wr16(AT(0x00, page + 0xF0), 0x0020);
    SceneCopyPiece(VER(0x00A2, 0x00A8), PTR(screen_palettes + 480), page);
    SceneCopyPiece(VER(0x00AB, 0x00B1), PTR(screen_palettes), page);
    SceneCopyColours();
    move_up(shown_palettes + 448, object_tiles_bank_1, 0x20);
    wr16(rival_gain_or_light_point_x, 0x00E0);
    wr16(rival_side_or_light_height, 0x0080);
    wr16(light_corner_4_height, 0x0080);
    wr16(light_corner_3_height, 0x0080);
    wr16(light_corner_2_height, 0x0080);
    SceneFlightPartDone();
    return PTR(shown_palettes + 448) + 0x20;
}

/*
 * @routine 7E:8E44 SceneFlightShowLight
 * WHAT IT DOES: Switches the picture registers for the last part: mode 4, the first layer lit by the second
 * and the sprites inside the window of the light.
 * HOW: The window's edges come line by line from the table made each frame. The task then ends itself.
 * WAITS: no; it runs in the vertical blank.
 * Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
 */
bool SceneFlightShowLight(u16 task)
{
    wr8(CGADSUB, 0x21);
    wr8(COLDATA, 0xE0);
    wr8(TM, 0x01);
    wr8(TS, 0x12);
    wr8(BGMODE, 4);
    wr8(BG2SC, 0x4C);
    wr8(BG12NBA, 0x06);
    wr8(BG3SC, 0x60);
    wr8(W12SEL, 0x30);
    wr8(TSW, 0x02);
    wr8(WH0, 0);
    wr8(WH2, 0);
    wr8(SETINI, 0);
    SceneSetLineTransfers(LIGHT_LINES);
    wr8(line_table_channels, 0x01);
    SceneEndBlankTask(task);
    return true;
}

/*
 * @routine 7E:90A7 SceneClearVideoLowBytes
 * WHAT IT DOES: Fills the low bytes of a stretch of video memory with zero.
 * HOW: Sets the kind of transfer and goes on into the routine that does it.
 * WAITS: no.
 * Entry: count how many bytes, from where video memory's address stands. Exit: nothing.
 */
void SceneClearVideoLowBytes(u16 count)
{
    SceneClearVideo(count, 0x1808);
}

/*
 * @routine 7E:90AA SceneClearVideo
 * WHAT IT DOES: Fills a stretch of video memory with zero.
 * HOW: A transfer that reads one byte over and over; the byte is a zero kept in the program.
 * WAITS: no.
 * Entry: count how many bytes, way the kind of transfer and the register it goes to. Exit: nothing.
 */
void SceneClearVideo(u16 count, u16 way)
{
    wr16(DAS7L, count);
    wr16(DMAP7, way);
    wr16(A1T7L, 0x350B);
    wr8(A1B7, 0x7E);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine 7E:96FB SceneFlightStopScaling
 * WHAT IT DOES: Stops the scaling of the flyer.
 * HOW: The main loop gets a routine that does nothing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlightStopScaling(void)
{
    wr16(main_loop_routine, at_SceneDoNothing);
}

/*
 * @routine 7E:9F2B SceneRollUploadLetters
 * WHAT IT DOES: Sends the letters' tiles for the ending flight's staff roll to video memory.
 * HOW: Sets place and size and goes on into the routine that sends a piece and ends the task.
 * WAITS: no; it runs in the vertical blank.
 * Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
 */
bool SceneRollUploadLetters(u16 task)
{
    wr16(VMADDL, 0x5000);
    SceneRollUploadAndEnd(0x0400, 0x0A00, task);
    return true;
}

/*
 * @routine 7E:9F39 SceneRollUploadMap
 * WHAT IT DOES: Sends the map of the picture behind the staff roll to video memory.
 * HOW: Sets place and size and goes on into the routine that sends a piece and ends the task.
 * WAITS: no; it runs in the vertical blank.
 * Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
 */
bool SceneRollUploadMap(u16 task)
{
    wr16(VMADDL, 0x4C00);
    SceneRollUploadAndEnd(0x1000, 0x0800, task);
    return true;
}

/*
 * @routine 7E:9F47 SceneRollUploadPattern
 * WHAT IT DOES: Sends the tiles of the picture behind the staff roll to video memory.
 * HOW: Sets place and size and goes on into the routine that sends a piece and ends the task.
 * WAITS: no; it runs in the vertical blank.
 * Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
 */
bool SceneRollUploadPattern(u16 task)
{
    wr16(VMADDL, 0x0000);
    SceneRollUploadAndEnd(0x0F00, 0x0100, task);
    return true;
}

/*
 * @routine 7E:9F53 SceneRollUploadAndEnd
 * WHAT IT DOES: Sends one piece of the staff roll's pictures and ends the task that asked for it.
 * HOW: Goes on in the loop over the tasks.
 * WAITS: no.
 * Entry: from the piece's place in the high half of work RAM, count its bytes, task the offset in the list
 * the loop had saved. Exit: nothing.
 */
void SceneRollUploadAndEnd(u16 from, u16 count, u16 task)
{
    SceneRollUpload(from, count);
    SceneEndBlankTask(task);
}

/*
 * @routine 7E:9F59 SceneRollUpload
 * WHAT IT DOES: Sends one piece of the staff roll's pictures to video memory.
 * HOW: One transfer of words.
 * WAITS: no.
 * Entry: from the piece's place in the high half of work RAM, count its bytes. Exit: nothing.
 */
void SceneRollUpload(u16 from, u16 count)
{
    wr16(DAS7L, count);
    wr16(A1T7L, from);
    wr16(DMAP7, 0x1801);
    wr8(A1B7, 0x7F);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine 7E:9F73 SceneRollClearTiles
 * WHAT IT DOES: Clears the tiles behind the picture's own, so that nothing of the part before shows.
 * HOW: A transfer of a zero, then the task ends itself.
 * WAITS: no; it runs in the vertical blank.
 * Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
 */
bool SceneRollClearTiles(u16 task)
{
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x20A0);
    SceneClearVideo(0x06C0, 0x1809);
    SceneEndBlankTask(task);
    return true;
}
