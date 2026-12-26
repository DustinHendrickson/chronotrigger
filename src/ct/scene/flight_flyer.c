/* The flyer of the ending flight: its picture made larger and smaller, the four ready pictures it is shown in
   later, and the two small companions that move beside it. */
#include "ct.h"

enum {
    COMPANION_MOTION = VER(0xA60A, 0xA59A),
    TASK_FLYER_UPLOAD = VER(0x9CE2, 0x9C72),
    SHOWS_BELOW = 0xEAEA,           /* what stands in the sprite routine: draw also below the screen */
    SKIPS_BELOW = 0xD8B0,           /* or leave out what is below it */
    TEST_COMPARES = 0xE0C9,         /* what stands in the instruction nothing reaches */
    TEST_LOADS = 0xE0A9,
    SCREEN_LINES = 0x00E0
};

/* Half a height into a line table: the upper part, and the lower one with the odd line. */
static void put_halves(u8 height, u32 upper, u32 lower)
{
    u8 half = height >> 1;

    wr8(upper, half);
    wr8(lower, (u8)(half + (height & 1)));
}

/*
 * @routine 7E:8850 SceneFlyerDraw
 * WHAT IT DOES: Draws the scaled flyer as large sprites with its middle at the flyer's place, and cuts it out
 * of the picture with a window.
 * HOW: Half the size is taken from the place. The window's line table gets the lines above the flyer, its
 * height and its left and right edges. The small flyer has 8 sprites, the large one 16.
 * WAITS: no. It runs as a task of the frame or of the vertical blank.
 * Entry: nothing. Exit: the Y register as the sprite routine left it.
 */
u16 SceneFlyerDraw(void)
{
    u8 edge, height;
    u32 list;

    wr8(scene_scratch + 4, rd8(scene_work_4c) >> 1);
    edge = rd8(object_b_work_04);
    edge = (u8)(edge - rd8(scene_scratch + 4));
    wr8(sprite_offset_y, edge);
    put_halves(edge, flyer_window_above_1, flyer_window_above_2);
    edge = rd8(object_b_work_02);
    edge = (u8)(edge - rd8(scene_work_4c));
    wr8(sprite_offset_x, edge);
    wr8(flyer_window_left_1, edge);
    wr8(flyer_window_left_2, edge);
    edge = edge >= 0xC0 ? 0xFF : (u8)(edge + 0x40);
    wr8(flyer_window_right_1, edge);
    wr8(flyer_window_right_2, edge);
    wr8(sprite_offset_x + 1, 0);
    wr8(sprite_offset_y + 1, 0);
    if (rd8(flyer_is_large) == 0) {
        height = 0x10;
        list = small_flyer_sprites;
    } else {
        height = 0x20;
        list = large_flyer_sprites;
    }
    wr8(flyer_window_lines_1, height);
    wr8(flyer_window_lines_2, height);
    return SceneDrawLargeParts(PTR(list));
}

/*
 * @routine 7E:891B SceneFlyerPickPicture
 * WHAT IT DOES: Picks the picture of the flyer that fits the way it is turned.
 * HOW: Adds half a step to the angle and goes on into the routine that works out the place.
 * WAITS: no.
 * Entry: carry goes into the sum. Exit: nothing.
 */
void SceneFlyerPickPicture(bool carry)
{
    SceneFlyerSetPicture((u16)(rd16(view_angle) + 0x0010 + carry));
}

/*
 * @routine 7E:8921 SceneFlyerSetPicture
 * WHAT IT DOES: Turns an angle into the place of the flyer's picture for it.
 * HOW: 32 pictures go round the circle; the pictures are 1 KB apart.
 * WAITS: no.
 * Entry: angle 0 to 1023, what is above does not count. Exit: nothing.
 */
void SceneFlyerSetPicture(u16 angle)
{
    wr16(scene_work_4e, (u16)(((angle & 0x03E0) << 5) + 0x1200));
    SceneFlyerDone();
}

/*
 * @routine 7E:892F SceneFlyerDone
 * WHAT IT DOES: Nothing: the return two routines share.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlyerDone(void)
{
}

/*
 * @routine 7E:8930 SceneFlyerScale
 * WHAT IT DOES: Makes the flyer's picture in its present size, unless the last one still waits to be sent. It
 * is what the main loop runs during the ending flight.
 * HOW: The large flyer has twice the lines and bytes of the small one. 2048 through the scale is the size on
 * the screen. The scaling routine makes the picture and the copy routine written at the start puts it into
 * the order of tiles. The smaller the picture, the fewer sprites the list for it is set to draw.
 * WAITS: no.
 * Entry: carry goes into the division. Exit: carry, or whether the scale is 256 or more.
 */
bool SceneFlyerScale(bool carry)
{
    u16 scale;
    u8 sprites;

    if (rd16(scaler_picture_waits) != 0) {
        SceneFlyerDone();
        return carry;
    }
    if (rd16(flyer_is_large) == 0) {
        wr16(scaler_lines, 0x0020);
        wr16(scaler_size, 0x0400);
    } else {
        wr16(scaler_size, 0x0800);
        wr16(scaler_lines, 0x0040);
    }
    scale = rd16(object_b_work_00) & 0x01FF;
    wr16(scaler_scale, scale);
    wr16(figure_tiles_at_or_flyer_scale, scale);
    wr16(scaler_picture, rd16(scene_work_4e));
    wr16(scaler_target_or_whirl_scroll, 0x0200);
    wr16(scaler_next_or_whirl_row_y, 0x0200);
    wr16(scene_scratch + 2, rd16(scaler_scale));
    SceneDivideHighByte(0x0800, carry);
    wr16(scene_work_4c, rd16(scene_scratch + 4));
    scale = rd16(scaler_scale);
    wr16(scaler_step, (u16)(scale << 1));
    wr16(scaler_blocks_or_whirl_turn, 0x0004);
    SystemScalePicture((scale & 0x8000) != 0);
    ScenePictureToTiles();
    scale = rd16(figure_tiles_at_or_flyer_scale);
    if (rd8(flyer_is_large) == 0) {
        sprites = scale < 0x0080 ? 9 : scale < 0x0100 ? 3 : 2;
        wr8(small_flyer_sprites, sprites);
    } else {
        sprites = scale < 0x0080 ? 17 : scale < 0x0100 ? 5 : 2;
        wr8(large_flyer_sprites, sprites);
    }
    inc16(scaler_picture_waits);
    return scale >= 0x0100;
}

/*
 * @routine 7E:89C0 SceneFlyerUploadScaled
 * WHAT IT DOES: Sends the flyer's scaled picture to video memory once a new one is ready.
 * HOW: One copy, 1 KB for the small flyer and 2 KB for the large one.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneFlyerUploadScaled(void)
{
    if (rd8(scaler_picture_waits) == 0) {
        return;
    }
    wr16(VMADDL, 0x5800);
    wr16(DAS7L, rd16(scaler_size));
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr16(A1T7L, PTR(scene_buffer_one));
    wr8(A1B7, 0);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, 0x80);
    wr8(scaler_picture_waits, 0);
}

/*
 * @routine 7E:9BB8 SceneCompanionStart
 * WHAT IT DOES: Gives the two companions of the flyer their first motion and their places on the screen.
 * HOW: The place is one word, the column in its low byte and the row in its high one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneCompanionStart(void)
{
    SceneCompanionNextMotion(0);
    wr16(DP(companion_x, 0), 0x7080);
    SceneCompanionNextMotion(2);
    wr16(DP(companion_x, 2), 0x60A0);
}

/*
 * @routine 7E:9BD8 SceneCompanionNextMotion
 * WHAT IT DOES: Picks the next motion of a companion: one of four at random, or the last one when the script
 * has asked for the end.
 * HOW: A motion is a list of times and pictures. The random number is thrown again when it is 5 or more,
 * which two bits never are; the fifth motion of the table is only reached through the script.
 * WAITS: no.
 * Entry: companion 0 or 2. Exit: nothing.
 */
void SceneCompanionNextMotion(u16 companion)
{
    u16 motion = COMPANION_MOTION;

    if (rd16(companions_leave) == 0) {
        u16 pick;

        do {
            pick = SceneRandomByte() & 3;
        } while (pick >= 5);
        motion = rd16(companion_motions + (pick << 1));
    }
    wr16(DP(companion_motion_place, companion), motion);
    wr16(DP(companion_frames_left, companion), 1);
}

/*
 * @routine 7E:9BF9 SceneCompanionDraw
 * WHAT IT DOES: Moves the two companions on and draws them.
 * HOW: When a picture's time is up the next time and picture of the list come; a time of 0 ends the list and
 * a new motion is picked. While they are drawn, the test in the sprite routine that leaves out what is below
 * the screen is taken out of it, and put back afterwards.
 * WAITS: no.
 * Entry: nothing. Exit: the Y register as the sprite routine left it.
 */
u16 SceneCompanionDraw(void)
{
    u16 frames, y = 0;

    wr16(sprites_unused_test, TEST_COMPARES);
    for (u16 companion = 0; companion != 4; companion = (u16)(companion + 2)) {
        if (dec16(DP(companion_frames_left, companion)) == 0) {
            for (;;) {
                inc16(DP(companion_motion_place, companion));
                inc16(DP(companion_motion_place, companion));
                frames = rd16(AT(0x7E, rd16(DP(companion_motion_place, companion)))) & 0xFF;
                if (frames != 0) {
                    break;
                }
                SceneCompanionNextMotion(companion);
            }
            wr16(DP(companion_frames_left, companion), frames);
            inc16(DP(companion_motion_place, companion));
        }
        wr16(sprite_offset_x, rd16(DP(companion_x, companion)));
        wr16(sprite_offset_y, rd16(DP(rival_orders_or_companion_y, companion)));
        wr16(scene_scratch, rd16(sprites_below_branch));
        wr16(sprites_below_branch, SHOWS_BELOW);
        y = SceneDrawLargeSprites(rd16(AT(0x7E, rd16(DP(companion_motion_place, companion)))));
        wr16(sprites_below_branch, rd16(scene_scratch));
    }
    wr16(sprites_unused_test, TEST_LOADS);
    return y;
}

/*
 * @routine 7E:9C58 SceneFlyerDrawPicture
 * WHAT IT DOES: Draws the flyer in one of its four ready pictures, cuts it out with the window, and lets a
 * small part of it move.
 * HOW: When the script asks for another picture a task to send it is started. The place is the object's and
 * the sway, both turned round. The window's line table gets the edges and the picture's width and height.
 * Every fourth frame two sprites of the list get the next of three pairs of tiles.
 * WAITS: no.
 * Entry: nothing. Exit: the Y register as the sprite routine left it.
 */
u16 SceneFlyerDrawPicture(void)
{
    u8 value, part;
    u16 picture;

    wr16(sprite_offset_x, 0);
    wr16(sprite_offset_y, 0);
    value = rd8(flyer_ready_picture);
    if (value != rd8(flyer_ready_picture_shown)) {
        wr8(flyer_ready_picture_shown, value);
        SceneAddBlankTask(TASK_FLYER_UPLOAD);
    }
    value = rd8(object_b_work_02);
    value = (u8)-(value + rd8(rival_screen_y_or_sway_x));
    wr8(sprite_offset_x, value);
    wr8(flyer_window_left_1, value);
    wr8(flyer_window_left_2, value);
    value = (u8)(value + rd8(figures_left_or_flyer_width));
    wr8(flyer_window_right_1, value);
    wr8(flyer_window_right_2, value);
    value = rd8(object_b_work_04);
    value = (u8)-(value + rd8(rival_speed_or_sway_y));
    wr8(sprite_offset_y, value);
    put_halves(value, flyer_window_above_1, flyer_window_above_2);
    put_halves(rd8(rival_ready_or_flyer_height), flyer_window_lines_1, flyer_window_lines_2);
    inc8(figures_turned_or_flyer_frames);
    if (rd8(figures_turned_or_flyer_frames) == 4) {
        wr8(figures_turned_or_flyer_frames, 0);
        part = (u8)(rd8(flyer_part_step) + 1);
        if (!((u8)(part - 3) & 0x80)) {
            part = 0;
        }
        wr8(flyer_part_step, part);
        part = (u8)(part << 2) | 0xE0;
        wr8(flyer_part_tile_1, part);
        wr8(flyer_part_tile_2, (u8)(part + 2));
    }
    picture = (rd8(flyer_ready_picture) & 3) << 3;
    return SceneDrawLargeSprites(rd16(flyer_ready_sprites + picture));
}

/*
 * @routine 7E:9CE2 SceneFlyerUploadPicture
 * WHAT IT DOES: Sends the picture of the flyer the script has asked for, and notes its width and height.
 * HOW: A table of eight bytes a picture gives where its 2 KB of tiles lie, its sprites and its size. The task
 * then ends itself.
 * WAITS: no; it runs in the vertical blank.
 * Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
 */
bool SceneFlyerUploadPicture(u16 task)
{
    u16 picture = (rd8(flyer_ready_picture) & 3) << 3;

    wr16(A1T7L, rd16(flyer_ready_tiles + picture));
    wr16(DAS7L, 0x0800);
    wr16(VMADDL, 0x5800);
    wr16(DMAP7, 0x1801);
    wr8(figures_left_or_flyer_width, rd8(flyer_ready_widths + picture));
    wr8(rival_ready_or_flyer_height, rd8(flyer_ready_heights + picture));
    wr8(A1B7, 0x7F);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, 0x80);
    SceneEndBlankTask(task);
    return true;
}

/*
 * @routine 7E:A03D SceneDrawLargeSprites
 * WHAT IT DOES: Puts a list of large sprites into the list for the next picture, leaving out those below the
 * screen.
 * HOW: The list is read through the port to work RAM: a count, one more than there are, then tile, colors,
 * column and row of each. The branch that leaves out a sprite is taken away by the routine for the companions
 * while it draws.
 * WAITS: no.
 * Entry: list its place in the first 64 KB of work RAM. Exit: the offset behind the last sprite.
 */
u16 SceneDrawLargeSprites(u16 list)
{
    u16 sprite, high, row;
    bool words = false;         /* a sprite left out goes back with the registers still wide */

    wr16(WMADDL, list);
    sprite = rd16(sprite_list_next);
    high = rd16(sprite_bits_next);
    wr8(WMADDH, 0);
    wr8(sprites_left, rd8(WMDATA));
    while ((words ? dec16(sprites_left) : dec8(sprites_left)) != 0) {
        if (words) {
            u16 pair;

            wr16(sprite_table + 2 + sprite, rd16(WMDATA));
            wr16(sprite_table + 3 + sprite, rd16(WMDATA));
            pair = rd16(WMDATA);
            wr16(sprite_table + sprite, (u16)(pair + rd16(sprite_offset_x)));
            row = LO(rd16(WMDATA));
        } else {
            u8 column;

            wr8(sprite_table + 2 + sprite, rd8(WMDATA));
            wr8(sprite_table + 3 + sprite, rd8(WMDATA));
            column = rd8(WMDATA);
            wr8(sprite_table + sprite, (u8)(column + rd8(sprite_offset_x)));
            row = rd8(WMDATA);
        }
        row = (u16)(row + rd16(sprite_offset_y));
        words = row >= SCREEN_LINES && rd16(sprites_below_branch) == SKIPS_BELOW;
        if (words) {
            continue;
        }
        wr8(sprite_table + 1 + sprite, LO(row));
        wr8(scene_over_or_bank_start + high, rd8(scene_over_or_bank_start + high) >> 2 | 0x80);
        sprite = (u16)(sprite + 4);
        if ((sprite & 0x0F) == 0) {
            high++;
        }
    }
    SceneDrawSpritesEnd(high, sprite);
    return sprite;
}

/*
 * @routine 7E:A090 SceneDrawSpritesTest
 * WHAT IT DOES: Ends the drawing of a list of sprites after a test whose result is not used. Nothing reaches
 * it.
 * HOW: The instruction loads or compares the number of the screen's lines, whichever the routine for the
 * companions has put there; neither changes anything that counts. Goes on into the ending.
 * WAITS: no.
 * Entry: high the place in the list's last part, sprite the offset of the next sprite. Exit: nothing.
 */
void SceneDrawSpritesTest(u16 high, u16 sprite)
{
    SceneDrawSpritesEnd(high, sprite);
}

/*
 * @routine 7E:A092 SceneDrawSpritesEnd
 * WHAT IT DOES: Notes how far the list of sprites for the next picture is filled.
 * HOW: Stores the two places.
 * WAITS: no.
 * Entry: high the place in the list's last part, sprite the offset of the next sprite. Exit: nothing.
 */
void SceneDrawSpritesEnd(u16 high, u16 sprite)
{
    wr16(sprite_bits_next, high);
    wr16(sprite_list_next, sprite);
}
