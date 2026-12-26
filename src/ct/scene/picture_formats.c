/* Unpacked pictures on their way to the picture memory in another form: tiles of bit planes as single dots,
   small tiles as large ones, and a map 32 wide in one that is 128 wide. */
#include "ct.h"

enum { DOTS_A_ROW = 8, ROWS_A_TILE = 8, TOP_PLANE_OF_4 = 3, TOP_PLANE_OF_8 = 7 };

/* The next dot of a row: one bit is shifted out of each plane, the highest plane first. */
static u8 next_dot(u32 planes, int top_plane)
{
    u8 dot = 0;
    int plane;

    for (plane = top_plane; plane >= 0; plane--) {
        u8 bits = rd8(planes + (u32)plane);

        wr8(planes + (u32)plane, (u8)(bits << 1));
        dot = (u8)(dot << 1 | bits >> 7);
    }
    return dot;
}

/*
 * @routine 7E:5AB2 SceneSendTilesAndMap
 * WHAT IT DOES: Sends unpacked tiles, then a map of 32 by 32 into the corner of the turning ground's 128 by
 * 128 map, and clears a stretch of the picture memory.
 * HOW: Of the map's words only the low bytes count; after each row come 96 empty places. The clearing copies
 * one fixed byte to the low bytes that follow.
 * WAITS: no.
 * Entry: the size and place of the tiles as the unpacking left them. Exit: the value of the last write, 128.
 */
u8 SceneSendTilesAndMap(void)
{
    enum { ROWS = 32, COLUMNS = 32, EMPTY = 96, START_CHANNEL_7 = 0x80 };
    int row, i;

    SceneSendUnpacked();
    wr16(WMADDL, 0x0200);
    wr8(VMAIN, 0x00);
    wr16(VMADDL, 0x0000);
    for (row = 0; row < ROWS; row++) {
        for (i = 0; i < COLUMNS; i++) {
            wr8(VMDATAL, rd8(WMDATA));
            (void)rd8(WMDATA);
        }
        for (i = 0; i < EMPTY; i++) {
            wr8(VMDATAL, 0);
        }
    }
    wr16(DMAP7, 0x1808);
    wr16(A1T7L, 0x350B);
    wr8(A1B7, 0x7E);
    wr16(DAS7L, 0x1000);
    wr8(MDMAEN, START_CHANNEL_7);
    return START_CHANNEL_7;
}

/*
 * @routine 7E:5E3C SceneSendDotTiles
 * WHAT IT DOES: Sends unpacked tiles of bit planes to the picture memory as the turning ground's tiles, a
 * byte a dot.
 * HOW: The routine for one tile and the step from tile to tile are written into the instructions beforehand:
 * 16 colours with a step of 16 more, or 256 colours with 48 more.
 * WAITS: no.
 * Entry: tiles how many. Exit: nothing.
 */
void SceneSendDotTiles(u16 tiles)
{
    u16 at = 0x0200;

    do {
        at = SceneSendDotTile(rd16(VER(dot_tile_routine, dot_tile_routine_jp)), at);
        at = (u16)(at + rd8(VER(dot_tile_step, dot_tile_step_jp)));
    } while (--tiles != 0);
}

/*
 * @routine 7E:5E54 SceneDotTile16
 * WHAT IT DOES: Sends one tile of 16 colours to the picture memory as 64 dots of a byte each.
 * HOW: A row's four planes are put side by side, and each dot takes one bit from each.
 * WAITS: no.
 * Entry: at where the tile lies among the unpacked data. Exit: the place 16 bytes on.
 */
u16 SceneDotTile16(u16 at)
{
    int dot;

    wr8(whirl_window_2_shown, ROWS_A_TILE);
    do {
        wr16(scene_work_3b, rd16(second_bank_start + at));
        wr16(whirl_window_1_shown, rd16(second_bank_start + 16 + at));
        at += 2;
        for (dot = 0; dot < DOTS_A_ROW; dot++) {
            wr8(VMDATAH, next_dot(scene_work_3b, TOP_PLANE_OF_4));
        }
    } while (dec8(whirl_window_2_shown) != 0);
    return at;
}

/*
 * @routine 7E:5EF8 SceneDotTile256
 * WHAT IT DOES: Sends one tile of 256 colours to the picture memory as 64 dots of a byte each.
 * HOW: As SceneDotTile16, with eight planes.
 * WAITS: no.
 * Entry: at where the tile lies among the unpacked data. Exit: the place 16 bytes on.
 */
u16 SceneDotTile256(u16 at)
{
    int dot;

    wr8(tile_rows_left_or_whirl_row_x, ROWS_A_TILE);
    do {
        wr16(scene_work_3b, rd16(second_bank_start + at));
        wr16(whirl_window_1_shown, rd16(second_bank_start + 16 + at));
        wr16(whirl_window_2_shown, rd16(second_bank_start + 32 + at));
        wr16(figure_upload_place, rd16(second_bank_start + 48 + at));
        at += 2;
        for (dot = 0; dot < DOTS_A_ROW; dot++) {
            wr8(VMDATAH, next_dot(scene_work_3b, TOP_PLANE_OF_8));
        }
    } while (dec8(tile_rows_left_or_whirl_row_x) != 0);
    return at;
}

/*
 * @routine 7E:66B0 SceneSendWidenedTiles
 * WHAT IT DOES: Sends unpacked tiles of 4 colours to the picture memory as tiles of 16 colours.
 * HOW: After the 8 words of each tile come 8 empty ones for the two planes it lacks.
 * WAITS: no.
 * Entry: tiles how many. Exit: 0.
 */
u16 SceneSendWidenedTiles(u16 tiles)
{
    int row;

    wr16(WMADDL, rd16(unpack_target));
    do {
        for (row = 0; row < ROWS_A_TILE; row++) {
            wr8(VMDATAL, rd8(WMDATA));
            wr8(VMDATAH, rd8(WMDATA));
        }
        for (row = 0; row < ROWS_A_TILE; row++) {
            wr16(VMDATAL, 0);
        }
    } while (--tiles != 0);
    return 0;
}
