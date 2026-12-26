/* The whirl scene's pattern: a tile map of 32 by 32 that is turned and scaled tile by tile, by the
   processor. */
#include "ct.h"

/* A number from the sine table times the pattern's scale. */
static u16 times_scale(struct r_a16_c_n wave)
{
    u16 part = wave.n ? (u16)-wave.a : wave.a;
    u8 scale;

    wr8(M7A, LO(part));
    wr8(M7A, HI(part));
    scale = rd8(view_size) >> 2;
    wr8(M7B, scale);
    wr8(M7B, scale);
    part = rd16(MPYL) >> 3;
    return wave.n ? (u16)-part : part;
}

/*
 * @routine 7E:73C6 SceneWhirlSetTurn
 * WHAT IT DOES: Works out the four numbers that turn and scale the pattern, and the point it turns about.
 * HOW: The scale times the cosine stands for the steps along the lines and down them, times the sine for the
 * steps across; the picture chip multiplies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneWhirlSetTurn(void)
{
    u16 part;

    part = times_scale(SceneCosine(rd16(view_angle)));
    wr16(scaler_blocks_or_whirl_turn, part);
    wr16(scaler_lines, part);
    part = times_scale(SceneSine(rd16(view_angle)));
    wr16(scaler_picture_waits, part);
    wr16(scaler_picture, (u16)-part);
    part = rd16(view_scroll_x);
    wr16(scaler_size, part);
    wr16(scaler_scale, part);
    part = rd16(view_scroll_y);
    wr16(scaler_target_or_whirl_scroll, part);
    wr16(scaler_step, part);
}

/*
 * @routine 7E:7441 SceneWhirlTurnMap
 * WHAT IT DOES: Makes the turned tile map: for each of the 32 places of 27 or 28 rows, the tile of the
 * pattern that lies there. It is what the main loop runs in the whirl scene, over and over.
 * HOW: The steps are written into the adding instructions of the loops first. The start is moved back by half
 * the screen. Row and column are fractions; the high byte of the row goes through the multiplier (64 bytes a
 * row), the high byte of the column is added, and the sum is the place in the pattern. No sum clears the
 * carry first: it runs on from one to the next, and so into the caller.
 * WAITS: no; the multiplier's time passes while the column is worked out.
 * Entry: nothing. Exit: the carry of the last sum.
 */
bool SceneWhirlTurnMap(void)
{
    u16 sum, column, tile, to = PTR(scene_buffer_two);
    bool carry;

    wr16(whirl_rows_left, rd16(whirl_map_rows));
    wr16(whirl_tile_step_x, (u16)(rd16(scaler_blocks_or_whirl_turn) << 1));
    wr16(whirl_row_step_x, (u16)(rd16(scaler_picture_waits) << 1));
    wr16(whirl_row_step_y, rd16(scaler_lines));
    wr16(whirl_tile_step_y, rd16(scaler_picture));
    sum = (u16)(rd16(scaler_scale) << 4);
    sum = (u16)(sum + rd16(scaler_blocks_or_whirl_turn) + 1);
    sum = (u16)(sum - rd16(scaler_picture));
    wr16(tile_rows_left_or_whirl_row_x, (u16)-(sum << 5));
    sum = (u16)(rd16(scaler_step) << 4);
    sum = (u16)(sum + rd16(scaler_picture));
    sum = (u16)(sum + rd16(scaler_blocks_or_whirl_turn) + 1);
    carry = (sum & 0x1000) != 0;
    wr16(scaler_next_or_whirl_row_y, (u16)-(sum << 4));
    wr16(WRMPYA, 0x0040);
    do {
        wr16(whirl_tiles_left, 0x20);
        sum = rd16(scaler_next_or_whirl_row_y);
        sum = add16(sum, rd16(whirl_row_step_y), &carry);
        wr16(scaler_next_or_whirl_row_y, sum);
        wr16(picture_waits_or_whirl_y, sum);
        sum = rd16(tile_rows_left_or_whirl_row_x);
        sum = add16(sum, rd16(whirl_row_step_x), &carry);
        wr16(tile_rows_left_or_whirl_row_x, sum);
        wr16(scaler_end_or_whirl_x, sum);
        do {
            sum = rd16(picture_waits_or_whirl_y);
            sum = add16(sum, rd16(whirl_tile_step_y), &carry);
            wr16(picture_waits_or_whirl_y, sum);
            wr16(WRMPYB, W(LO(sum), HI(sum)));
            column = rd16(scaler_end_or_whirl_x);
            column = add16(column, rd16(whirl_tile_step_x), &carry);
            wr16(scaler_end_or_whirl_x, column);
            tile = add16(HI(column), rd16(RDMPYL), &carry);
            wr16(scene_over_or_bank_start + to, rd16(scene_buffer_one + (tile & 0x07FE)));
            to = (u16)(to + 2);
        } while (dec16(whirl_tiles_left) != 0);
    } while (dec16(whirl_rows_left) != 0);
    inc16(scene_work_3b);
    return carry;
}

/*
 * @routine 7E:783C SceneWhirlUploadMap
 * WHAT IT DOES: Sends the turned tile map to video memory once a new one is ready.
 * HOW: One copy of 2 KB. The place in video memory stands in the instruction and is another in the scene that
 * shares the routine.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneWhirlUploadMap(void)
{
    if (rd8(scene_work_3b) == 0) {
        return;
    }
    wr16(VMADDL, rd16(whirl_map_target));
    wr16(DMAP7, 0x1801);
    wr16(A1T7L, PTR(scene_buffer_two));
    wr8(VMAIN, 0x80);
    wr8(A1B7, 0);
    wr16(DAS7L, 0x0800);
    wr8(MDMAEN, 0x80);
    wr8(scene_work_3b, 0);
}
