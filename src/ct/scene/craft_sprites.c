/* The craft itself in the craft scene: its scaled picture, its sprites and the sparks and parts that move on
   it. */
#include "ct.h"

enum {
    PICTURE_TILES = 0x0A00,         /* the unpacked picture in the high half of work RAM */
    SCALED_TILES = 0x0200,
    SPRITES_WHOLE = 9,              /* one more than are drawn */
    SPRITES_TOP = 5,
    LIST_SPARKS = VER(0x8109, 0x8099),
    LIST_LOW_PARTS = VER(0x819B, 0x812B),
    LIST_HULL = VER(0x8122, 0x80B2),
    CRAFT_MOTION = VER(0x84F6, 0x8486),
    SPARK_LIST_REST = VER(0x8112, 0x80A2)
};

/*
 * @routine 7E:7F7D SceneCraftDrawShaking
 * WHAT IT DOES: Draws the craft low over the ground, shaking up and down, from three lists of sprites.
 * Nothing is known to reach it.
 * HOW: A random number, cut to what the script allows, moves the craft down; a random bit moves its lower
 * parts by one more. The object's place follows.
 * WAITS: no.
 * Entry: x a register the random numbers are mixed with, carry goes into the first sum. Exit: nothing.
 */
void SceneCraftDrawShaking(u16 x, bool carry)
{
    struct r_a16_y16_c drawn;
    struct r_a16_c random;
    u16 row;

    row = add16(rd16(object_b_work_02), 0x0080, &carry);
    wr16(sprite_offset_x, row);
    random = SceneRandom_a16(row, x, carry, 0x00);
    row = (u16)((random.a & rd16(scene_work_4a)) + 0x00A8);
    wr16(scene_work_46, row);
    wr16(object_b_growing_or_flyer_angle, row);
    wr16(sprite_offset_y, (u16)(row - 0x28));
    drawn = SceneDrawPartsClipped(LIST_SPARKS, row >= 0x28);
    random = SceneRandom_a16(drawn.a, x, drawn.c, 0x00);
    carry = random.c;
    row = add16(random.a & 1, rd16(scene_work_46), &carry);
    row = add16(row, 0x0012, &carry);
    wr16(sprite_offset_y, row);
    SceneDrawPartsClipped(LIST_LOW_PARTS, carry);
    row = rd16(scene_work_46);
    wr16(sprite_offset_y, (u16)(row - 0x28));
    SceneDrawPartsClipped(LIST_HULL, row >= 0x28);
}

/*
 * @routine 7E:8079 SceneCraftFlicker
 * WHAT IT DOES: Makes the sparks at the back of the craft flicker: each frame their tiles are drawn anew.
 * HOW: Writes into the list of sprites itself: two pairs of tile and colors, and then two groups of two
 * sprites each, the first 56 and the second 192 dots to the side. The second group is done by going on into
 * the routine for one.
 * WAITS: no.
 * Entry: a, x registers and carry the random numbers are mixed with. Exit: nothing.
 */
void SceneCraftFlicker(u16 a, u16 x, bool carry)
{
    struct r_a16_x16_c spark;
    struct r_x8_c left;

    spark = SceneCraftPickSpark(a, x, carry);
    wr16(spark_1_tile, spark.a);
    spark = SceneCraftPickSpark(spark.a, spark.x, spark.c);
    wr16(spark_2_tile, spark.a);
    wr16(WMADDL, SPARK_LIST_REST);
    wr8(WMADDH, 0x7E);
    wr8(scene_scratch, 0x38);
    left = SceneCraftTwoSparks(0x0038, LO(spark.x), spark.c);
    wr8(scene_scratch, 0xC0);
    SceneCraftTwoSparks(0x00C0, left.x, left.c);
}

/*
 * @routine 7E:80A6 SceneCraftTwoSparks
 * WHAT IT DOES: Writes two sprites of the craft's sparks, one of four pairs at random.
 * HOW: The second is done by going on into the routine for one.
 * WAITS: no.
 * Entry: a, x registers and carry the random number is mixed with; the high byte of a goes into the offset.
 * Exit: x the offset behind the pair, its low byte; the carry of the last sum.
 */
struct r_x8_c SceneCraftTwoSparks(u16 a, u8 x, bool carry)
{
    struct r_a8_c random = SceneRandom(LO(a), x, carry, 0x7E);
    struct r_x16_c spark;

    spark = SceneCraftOneSpark(W(HI(a), random.a & 0x18));
    spark = SceneCraftOneSpark(spark.x);
    return (struct r_x8_c){ LO(spark.x), spark.c };
}

/*
 * @routine 7E:80AF SceneCraftOneSpark
 * WHAT IT DOES: Writes one sprite of the craft's sparks through the port to work RAM.
 * HOW: Four bytes from a table; the third, the place across, is moved to the group's side.
 * WAITS: no.
 * Entry: at the offset in the table. Exit: x the offset of the next; the carry of the sum.
 */
struct r_x16_c SceneCraftOneSpark(u16 at)
{
    u8 column;
    bool carry = false;

    wr8(WMDATA, rd8(spark_sprites + at));
    at++;
    wr8(WMDATA, rd8(spark_sprites + at));
    at++;
    column = rd8(spark_sprites + at);
    column = add8(column, rd8(scene_scratch), &carry);
    wr8(WMDATA, column);
    at++;
    wr8(WMDATA, rd8(spark_sprites + at));
    at++;
    return (struct r_x16_c){ at, carry };
}

/*
 * @routine 7E:80D3 SceneCraftPickSpark
 * WHAT IT DOES: Picks the tile and colors of a spark, one of four at random.
 * HOW: Two bits of the random number are the offset in a table of words.
 * WAITS: no.
 * Entry: a, x registers and carry the random number is mixed with. Exit: a the tile and colors, x the offset,
 * and the random number's carry.
 */
struct r_a16_x16_c SceneCraftPickSpark(u16 a, u16 x, bool carry)
{
    struct r_a16_c random = SceneRandom_a16(a, x, carry, 0x7E);
    u16 at = random.a & 6;
    u16 spark = rd16(spark_tiles + at);

    wr16(scene_scratch, spark);
    return (struct r_a16_x16_c){ spark, at, random.c };
}

/*
 * @routine 7E:8205 SceneCraftDrawScaled
 * WHAT IT DOES: Puts the craft's scaled picture on the screen as large sprites, its middle at the craft's
 * place.
 * HOW: 1024 through the scale is half the height of the picture; the round window gets three dots more. From
 * scale 128 on the picture is small enough for four sprites instead of eight.
 * WAITS: no.
 * Entry: carry goes into the division. Exit: the Y register as the sprite routine left it.
 */
u16 SceneCraftDrawScaled(bool carry)
{
    u16 value;

    value = rd16(object_b_work_00);
    wr16(scene_scratch + 2, value);
    wr16(scaler_scale, value);
    SceneDivideHighByte(0x0400, carry);
    carry = true;
    value = rd16(object_b_work_04);
    value = sub16(value, rd16(scene_scratch + 4), &carry);
    wr16(sprite_offset_y, value);
    wr16(craft_window_size, add16(rd16(scene_scratch + 4), 3, &carry));
    wr16(sprite_offset_x, (u16)(rd16(object_b_work_02) + 4 + carry));
    wr8(craft_sprites, SPRITES_WHOLE);
    if (rd8(scaler_scale) >= 0x80) {
        wr8(craft_sprites, SPRITES_TOP);
    }
    return SceneDrawLargeParts(PTR(craft_sprites));
}

/*
 * @routine 7E:824A SceneCraftUpload
 * WHAT IT DOES: Sends the craft's scaled picture to video memory once a new one is ready.
 * HOW: One copy of 1 KB, 32 tiles.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneCraftUpload(void)
{
    if (rd8(scaler_picture_waits) == 0) {
        return;
    }
    wr16(VMADDL, 0x4000);
    wr16(DAS7L, 0x0400);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr16(A1T7L, PTR(scene_buffer_one));
    wr8(A1B7, 0);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, 0x80);
    wr8(scaler_picture_waits, 0);
}

/*
 * @routine 7E:8278 SceneCraftScale
 * WHAT IT DOES: Makes the craft's picture in its present size, unless the last one still waits to be sent. It
 * is what the main loop runs in the craft scene.
 * HOW: Sets the scaling routine's numbers (where the picture is, how many lines, the step), runs it, and has
 * the result put into the order of tiles by the copy routine that was written at the start.
 * WAITS: no.
 * Entry: carry is handed on. Exit: the carry of the scaling routine, or carry when nothing was done.
 */
bool SceneCraftScale(bool carry)
{
    u16 scale;

    if (rd16(scaler_picture_waits) != 0) {
        return carry;
    }
    wr16(scaler_picture, PICTURE_TILES);
    wr16(scaler_target_or_whirl_scroll, SCALED_TILES);
    wr16(scaler_next_or_whirl_row_y, SCALED_TILES);
    scale = rd16(scaler_scale);
    wr16(scaler_step, (u16)(scale << 1));
    wr16(scaler_lines, 0x0021);
    wr16(scaler_blocks_or_whirl_turn, 0x0004);
    wr16(scaler_size, 0x0400);
    carry = SystemScalePicture((scale & 0x8000) != 0);
    ScenePictureToTiles();
    wr16(scaler_picture_waits, 0x0001);
    return carry;
}

/*
 * @routine 7E:835B SceneCraftDrawParts
 * WHAT IT DOES: Draws the parts that move on the craft, picture after picture, at the craft's place.
 * HOW: A list says for how many frames to show each picture and which list of sprites it is; a 0 ends it and
 * it starts again.
 * WAITS: no.
 * Entry: nothing. Exit: the Y register as the sprite routine left it.
 */
u16 SceneCraftDrawParts(void)
{
    struct r_a16_y16_c drawn;

    if (dec16(scene_work_4c) == 0) {
        u16 frames;

        for (;;) {
            inc16(scene_work_4e);
            inc16(scene_work_4e);
            frames = rd16(AT(0x7E, rd16(scene_work_4e))) & 0xFF;
            if (frames != 0) {
                break;
            }
            wr16(scene_work_4e, CRAFT_MOTION);
        }
        wr16(scene_work_4c, frames);
        inc16(scene_work_4e);
    }
    wr16(sprite_offset_x, rd16(object_b_work_02));
    wr16(sprite_offset_y, rd16(object_b_work_04));
    drawn = SceneDrawPartsClipped(rd16(AT(0x7E, rd16(scene_work_4e))), false);
    return drawn.y;
}
