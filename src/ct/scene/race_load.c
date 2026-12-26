/* The bike race's set-up: pictures, colours, line transfers and the first tasks. */
#include "ct.h"

enum {
    SECOND_BANK = 0x7F,
    WATCHED = 0x40,             /* the scene's number, bit 6: the race that is only watched */
    NO_MUSIC = 0x20,
    OTHER_FORM = 0x0F,
    RACE_MUSIC = 0x2C,
    START_TRANSFER = 0x80,
    PRODUCT_TO_RAM = 0x3480,    /* a transfer from the matrix product's register to work RAM */
    TILE_LINES = 8,
    DRAWN_PICTURE_AT = 0x0200,  /* what the copy routine made here copies, in bank $7F, and where to */
    SPRITE_TILES_AT = 0x0C00
};

/* Clears a stretch of bank $7E with a transfer from the matrix product, which is 0. */
static void clear_ram(u16 from, u16 count)
{
    wr16(DMAP7, PRODUCT_TO_RAM);
    wr16(A1T7L, from);
    wr8(A1B7, 0x7E);
    wr16(DAS7L, count);
    wr8(MDMAEN, START_TRANSFER);
}

static void unpack_to(u16 target, u16 piece)
{
    wr16(unpack_target, target);
    SceneUnpack(piece);
}

/* Unpacks a piece and sends all of it, or as much as told, to video memory. */
static void unpack_to_video(u16 target, u16 piece, u16 count)
{
    wr16(VMADDL, target);
    SceneUnpack(piece);
    if (count != 0) {
        wr16(unpacked_size, count);
    }
    SceneSendUnpacked();
}

/*
 * @routine 7E:3B48 SceneRaceLoad
 * WHAT IT DOES: Sets up the bike race, the one that is played and the one that is only watched.
 * HOW: Starts the music, loads the fixed pictures and unpacks the bikes'. The bikes' tiles are put into
 * pictures of points, and mirrored copies of those are written behind them. Then come the line transfers, the
 * race's own numbers, and the two objects' scripts: one pair for the played race; for the watched one two
 * scripts take turns for the first object, and the window is set up for a wipe. Last the first object's
 * script is run once, the race's routines are written into the main loop and the ground's builder, the copy
 * routine for the scaled bikes is made, and a few bytes at its end are fetched from video memory.
 * WAITS: no; the light is off.
 * Entry: the scene's number and flags in work RAM. Exit: nothing.
 */
void SceneRaceLoad(void)
{
    u16 at, kept, turn;

    if (rd8(scene_number) & OTHER_FORM) {
        (void)inc8(scene_work_44);
    }
    if ((rd8(scene_number) & NO_MUSIC) == 0) {
        SceneStartMusic(RACE_MUSIC);
    }
    SceneRaceLoadPictures();
    unpack_to(0x0A00, 0x0006);
    unpack_to(0x8A00, 0x0009);
    move_up(AT(SECOND_BANK, 0x3800), AT(SECOND_BANK, 0x0A00), 0x2E00);
    kept = SceneRacePlaceTile(0x8A00, 0x3808);
    (void)SceneRacePlaceTile(kept, 0x3E08);
    at = SceneRacePlaceTile(kept, 0x4408);
    at = SceneRacePlaceTile(at, 0x4C0C);
    (void)SceneRacePlaceTile(at, 0x520C);

    /* the mirrored copies */
    wr8(WMADDH, 0x01);
    wr16(scene_unpack_buffer, 0x0020);
    wr16(WMADDL, 0x5A00);
    at = 0x0A00;
    for (int i = 0; i < 3; i++) {
        at = SceneRaceMirrorPicture(at);
    }
    at = 0x2C00;
    for (int i = 0; i < 2; i++) {
        at = SceneRaceMirrorPicture(at);
    }
    wr16(WMADDL, 0x7800);
    at = 0x3800;
    for (int i = 0; i < 3; i++) {
        at = SceneRaceMirrorPicture(at);
    }
    wr16(scene_unpack_buffer, 0x0018);
    SceneUnpack(0x000C);
    wr16(WMADDL, 0xAE00);
    at = 0x8A00;
    wr8(mirror_blocks_or_row_place, 0x0C);
    do {
        at = SceneRaceMirrorLines(at);
    } while (dec8(mirror_blocks_or_row_place) != 0);

    clear_ram(0xF000, 0x1000);
    clear_ram(0x0C00, 0x1200);
    wr16(scaler_end_or_whirl_x, 0x0A00);
    (void)SceneSetLineTransfers(PTR(race_line_transfers));
    wr8(line_table_channels, 0x3F);
    SceneRaceSetUp();
    if ((rd16(scene_number) & WATCHED) == 0) {
        wr16(object_a_script, 0x3F14);
        wr16(object_b_script, 0x400A);
        wr16(scene_fade_frames, 0x0808);
        wr8(line_table_channels, 0x3E);
        wr16(race_points_or_text_place, 0);
    } else {
        wr16(scene_fade_frames, 0x0808);
        wr16(window_shape_work_54, 0x007E);
        wr16(window_shape_work_52, 0xE000);
        wr16(window_shape_work_51, 0);
        wr8(window_wipe_kind_operand, 2);
        wr16(W12SEL, 0x0022);
        wr16(W34SEL, 0x0022);
        wr16(WOBJSEL, 0x0022);
        wr16(WH1, 0x00FF);
        wr16(TMW, 0x0417);
        turn = (u16)(rd16(watched_race_count) + 1);
        wr16(watched_race_count, turn);
        wr16(object_a_script, turn & 1 ? 0x40C3 : 0x404D);
        wr16(object_b_script, 0x415E);
    }
    /* what the set-up before last left in the register */
    (void)SceneObjectA(PTR(road_line_of_depth + 1 + 0xFF));
    wr16(scales_start_routine, at_SceneRaceRoadStart);
    wr16(main_loop_routine, at_SceneRaceScaleBikes);

    wr8(WMADDH, 0x7E);
    wr16(WMADDL, VER(0xB574, 0xB48C));
    SceneWriteCopyRoutine(SPRITE_TILES_AT, DRAWN_PICTURE_AT);
    wr16(BG1SC, 0x6460);
    wr8(BG3SC, 0x68);
    wr8(BG12NBA, 0x77);
    wr8(BG34NBA, 0x77);
    wr8(CGWSEL, 0x02);
    wr16(TM, 0x0417);
    wr8(VMAIN, 0x02);
    wr16(VMADDL, 0x0B00);
    wr16(DMAP7, 0x3980);
    wr16(A1T7L, VER(0xC995, 0xC8AD));
    wr8(A1B7, 0x7E);
    wr16(DAS7L, 0x0014);
    wr8(MDMAEN, START_TRANSFER);
}

/*
 * @routine 7E:3D72 SceneRaceWipe
 * WHAT IT DOES: A frame task: moves the wipe that opens and closes the watched race on by a step.
 * HOW: Calls the wipe and points the window's line transfer at that of its two tables just written.
 * WAITS: no.
 * Entry: noise any number, for the wipe's random numbers. Exit: nothing.
 */
void SceneRaceWipe(u8 noise)
{
    SystemWindowWipeEntry(noise);
    if (rd8(window_shape_work_51) & 1) {
        wr16(A1T0L, PTR(race_wipe_table_1));
    } else {
        wr16(A1T0L, PTR(race_wipe_table_2));
    }
}

/*
 * @routine 7E:3D8C SceneRaceLoadPictures
 * WHAT IT DOES: Loads the race's fixed pictures: the road, the layers behind it, the sprites, and the
 * colours.
 * HOW: Clears a stretch of video memory first by a transfer that reads the same two bytes of 0 over and over.
 * Then one piece of packed data after the other is unpacked and sent on; of the road's tiles each is doubled
 * first.
 * WAITS: no; the light is off.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceLoadPictures(void)
{
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x4000);
    wr16(DMAP7, 0x1809);
    wr16(A1T7L, 0x350B);
    wr8(A1B7, 0x7E);
    wr16(DAS7L, 0x1000);
    wr8(MDMAEN, START_TRANSFER);

    wr8(unpack_target_high + 1, 0);
    unpack_to(0x2000, 0x000F);
    (void)SceneCopyColours();
    SceneUnpackToHighRam();

    wr16(VMADDL, 0x0000);
    SceneUnpack(0x0015);
    wr8(scene_scratch, 0);
    wr8(scene_scratch + 2, 0x19);
    SceneSendUnpacked();
    wr16(VMADDL, 0x0000);
    SceneUnpack(0x0018);
    SceneDoubleTiles(0);
    SceneUploadMode7Map();
    SceneUnpack(0x001B);
    SceneDoubleTiles(0);
    SceneUploadMode7Map();

    wr8(VMAIN, 0x80);
    wr8(scene_scratch, 1);
    wr8(scene_scratch + 2, 0x18);
    unpack_to_video(0x7000, 0x0027, 0);
    unpack_to_video(0x7100, 0x002A, 0);
    unpack_to_video(0x5000, 0x0012, 0);

    wr16(AT(0x7E, 0xE100), 0);
    move_up(AT(0x7E, 0xE101), AT(0x7E, 0xE100), 0x3F);
    wr16(DMAP7, PRODUCT_TO_RAM);
    wr16(A1T7L, 0x0300);
    wr8(A1B7, SECOND_BANK);
    wr16(DAS7L, 0x0700);
    wr8(MDMAEN, START_TRANSFER);

    unpack_to_video(0x6000, 0x001E, 0x0800);
    unpack_to_video(0x6800, 0x0024, 0x0800);
    unpack_to_video(0x6400, 0x0021, 0x0800);
}

/*
 * @routine 7E:3EB7 SceneRacePlaceTile
 * WHAT IT DOES: Puts a small tile of 8 by 8 points into a picture 64 points wide.
 * HOW: Eight block moves of a line each.
 * WAITS: no.
 * Entry: from the tile, to its place in the picture, both in bank $7F. Exit: the place after the tile.
 */
u16 SceneRacePlaceTile(u16 from, u16 to)
{
    wr16(scene_scratch, TILE_LINES);
    do {
        move_up(AT(SECOND_BANK, to), AT(SECOND_BANK, from), 8);
        from += 8;
        to += 8 + 0x38;
    } while (dec16(scene_scratch) != 0);
    return from;
}

/*
 * @routine 7E:3ECD SceneRaceMirrorPicture
 * WHAT IT DOES: Writes a mirrored copy of a picture 24 lines high.
 * HOW: Three times eight lines.
 * WAITS: no.
 * Entry: line the picture's first line in bank $7F; the work RAM port at the copy's place. Exit: the line
 * after it.
 */
u16 SceneRaceMirrorPicture(u16 line)
{
    line = SceneRaceMirrorLines(line);
    line = SceneRaceMirrorLines(line);
    return SceneRaceMirrorLines(line);
}

/*
 * @routine 7E:3ED3 SceneRaceMirrorLines
 * WHAT IT DOES: Writes a mirrored copy of eight lines of a picture.
 * HOW: Of each line of 64 points, 32 are read backwards from the width given and written through the work RAM
 * port; 32 points of 0 fill the line. The first point read lies just behind the width.
 * WAITS: no.
 * Entry: line the first line in bank $7F; the picture's width there too; the port at the copy's place. Exit:
 * the line after the last.
 */
u16 SceneRaceMirrorLines(u16 line)
{
    for (int lines = 0; lines < TILE_LINES; lines++) {
        u16 at = (u16)(line + rd16(scene_unpack_buffer));

        for (int i = 0; i < 32; i++) {
            wr8(WMDATA, rd8(second_bank_start + at));
            at--;
        }
        for (int i = 0; i < 32; i++) {
            wr8(WMDATA, 0);
        }
        line += 64;
    }
    return line;
}
