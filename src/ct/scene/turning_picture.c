/* A picture that turns and grows over moving stars, and what other scenes use of it: the picture's matrix and
   the stars. */
#include "ct.h"

enum {
    CHANNEL_7 = 0x80,
    STARS_END = 0x0200,         /* 128 stars of 4 bytes */
    MIDDLE_COLUMN = 0x80,
    MIDDLE_LINE = 0x70,
    /* packed pictures, by their place in the list of them */
    PACKED_TILES = 0x2D,
    PACKED_SPRITES = 0x33,
    PACKED_MAP = 0x30,
    PACKED_LISTED_TILES = 0x42,
    /* plain blocks, by their place in the same list */
    BLOCK_TILE_LIST = 0x3F,
    BLOCK_COLOURS_1 = 0x3C,
    BLOCK_COLOURS_2 = 0x36
};

/* A scroll, centre or matrix register takes its two bytes one after the other. */
static void write_twice(u32 reg, u32 place)
{
    wr8(reg, rd8(place));
    wr8(reg, rd8(place + 1));
}

/*
 * @routine 7E:53BB SceneTurningPictureSetUp
 * WHAT IT DOES: Sets up the scene with a picture that turns and grows over moving stars: pictures, map,
 * colours, object scripts, stars and the screen's layers.
 * HOW: The large picture's dots are unpacked, split two to a byte and sent to the picture memory's high
 * bytes; its map goes to the low bytes. The object scripts run once before the first picture is shown.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneTurningPictureSetUp(void)
{
    enum { SCRIPT_PICTURE = 0x552A, SCRIPT_STARS = 0x5568, ONLY_SPRITES = 0x0010, MODE_7 = 0x07 };
    struct r_a8_y16_c stars;
    u16 count, y;

    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x0000);
    wr8(unpack_target_high + 1, 0x00);
    wr16(unpack_target, 0x0C00);
    SceneUnpack(PACKED_TILES);
    count = rd16(unpacked_size);
    wr16(unpacked_size, (u16)(count << 1));
    SceneSpreadPoints(count);
    wr8(unpack_target_high + 1, 0x7F);
    wr16(unpack_target, 0x0200);
    wr8(scene_scratch, 0);
    wr8(scene_scratch + 2, 0x19);
    SceneSendUnpacked();

    wr8(unpack_target_high + 1, 0);
    wr8(scene_scratch + 1, 0);
    wr8(scene_scratch, 0x60);
    SceneCopyPiece(BLOCK_TILE_LIST, 0x0C00, 0);
    wr8(unpack_target_high + 1, 0x7F);
    wr16(unpack_target, 0x0200);
    SceneUnpack(PACKED_LISTED_TILES);
    wr16(VMADDL, 0x4000);
    SceneSendByTileList();
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    wr16(VMADDL, 0x4600);
    SceneUnpack(PACKED_SPRITES);
    SceneSendUnpacked();

    wr16(VMADDL, 0x0000);
    SceneUnpack(PACKED_MAP);
    SceneSpaceTiles();
    wr8(VMAIN, 0);
    wr8(DMAP7, 0);
    wr8(BBAD7, 0x18);
    wr16(A1T7L, 0x2200);
    wr8(A1B7, 0x7F);
    wr16(DAS7L, 0x0380);
    wr8(MDMAEN, CHANNEL_7);
    SceneClearVideoLowBytes(0x3C80);

    wr8(unpack_target_high + 1, 0);
    wr8(scene_scratch + 1, 0);
    wr8(scene_scratch, 0x20);
    SceneCopyPiece(BLOCK_COLOURS_1, 0x2200, 0);
    wr8(scene_scratch, (u8)(rd8(scene_scratch) << 1));
    y = SceneCopyPiece(BLOCK_COLOURS_2, 0x2300, 0);
    wr8(shown_palettes, 0);
    wr8(shown_palettes + 1, 0);
    wr16(object_a_script, SCRIPT_PICTURE);
    wr16(object_b_script, SCRIPT_STARS);
    wr16(TM, ONLY_SPRITES);
    stars = SceneObjectA(y);
    SceneStarsScatter(stars.a, stars.c);

    wr8(BGMODE, MODE_7);
    wr8(M7SEL, 0x80);
    wr16(scene_fade_frames, 0x0606);
    wr16(BG1SC, 0x6460);
    wr8(BG3SC, 0x68);
    wr8(BG12NBA, 0x55);
    wr8(BG34NBA, 0x55);
    wr8(CGWSEL, 0x02);
}

/*
 * @routine 7E:54EA SceneSendByTileList
 * WHAT IT DOES: Sends 96 sprite tiles to the picture memory in the order of a list.
 * HOW: Each byte of the list is a tile's number; its 32 bytes go out as 16 words. The count is kept at the
 * end of work RAM.
 * WAITS: no.
 * Entry: the tiles unpacked, the list in place, the picture memory's address set. Exit: nothing.
 */
void SceneSendByTileList(void)
{
    enum { TILES = 0x60, WORDS_A_TILE = 16 };
    u16 tile;
    int i;

    wr16(WMADDL, 0x0C00);
    wr8(WMADDH, 0x00);
    wr16(tiles_to_send, TILES);
    do {
        tile = (u16)((rd16(WMDATA) & 0x00FF) << 5);
        for (i = 0; i < WORDS_A_TILE; i++) {
            wr16(VMDATAL, rd16(scene_unpack_buffer + tile));
            tile += 2;
        }
    } while (dec16(tiles_to_send) != 0);
}

/*
 * @routine 7E:55F9 SceneStarsQuicken
 * WHAT IT DOES: A frame task: a number of the stars' object script grows by two.
 * HOW: Adds to the object's sixth word.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneStarsQuicken(void)
{
    u16 value = rd16(object_b_growing_or_flyer_angle);

    wr16(object_b_growing_or_flyer_angle, (u16)(value + 2));
}

/*
 * @routine 7E:5640 ScenePictureNextScript
 * WHAT IT DOES: Called by the stars' object script: starts the picture's next script, and puts all stars
 * behind it.
 * HOW: The branch that picks a star's priority is written over, so that it always goes on to the low one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScenePictureNextScript(void)
{
    enum { NEVER_BRANCH = 0x0080, SCRIPT_NEXT = 0x5604 };

    wr16(star_priority_opcode, NEVER_BRANCH);
    wr16(object_a_script, SCRIPT_NEXT);
}

/*
 * @routine 7E:564D ScenePictureLastScript
 * WHAT IT DOES: Called by the stars' object script: starts the picture's last script.
 * HOW: Sets the place the other object's script goes on from.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScenePictureLastScript(void)
{
    enum { SCRIPT_LAST = 0x5635 };

    wr16(object_a_script, SCRIPT_LAST);
}

/*
 * @routine 7E:5654 ScenePictureShow
 * WHAT IT DOES: Puts the turning picture on the screen as it was worked out: its turn and size, its centre
 * and its place.
 * HOW: The four numbers of the matrix, the two of the centre and the two scrolls go out a byte at a time.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void ScenePictureShow(void)
{
    write_twice(M7A, matrix_a_or_phase);
    write_twice(M7B, matrix_b_or_line_step);
    write_twice(M7C, matrix_c_or_turn_added);
    write_twice(M7D, matrix_d);
    write_twice(M7X, view_centre_x);
    write_twice(M7Y, view_centre_y);
    write_twice(BG1HOFS, view_scroll_x);
    write_twice(BG1VOFS, view_scroll_y);
}

/*
 * @routine 7E:56A9 ScenePictureTurn
 * WHAT IT DOES: Turns the picture on by one frame's step and works out its matrix.
 * HOW: The step is 22, or 23 with the carry it is entered with; a full turn is 1024.
 * WAITS: no.
 * Entry: c the carry. Exit: nothing.
 */
void ScenePictureTurn(bool c)
{
    u16 angle = rd16(view_angle);

    wr16(view_angle, add16(angle, 0x0016, &c));
    ScenePictureMatrix();
}

/*
 * @routine 7E:56B4 ScenePictureMatrix
 * WHAT IT DOES: Works out the turning picture's matrix from its angle and its size.
 * HOW: The cosine times the size is the first and the last number, the sine times the size the second, and
 * the third is its opposite.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScenePictureMatrix(void)
{
    struct r_a16_c_n part;
    u16 value;

    part = SceneCosine(rd16(view_angle));
    value = ScenePictureScale(part.a, part.n);
    wr16(matrix_a_or_phase, value);
    wr16(matrix_d, value);
    part = SceneSine(rd16(view_angle));
    value = ScenePictureScale(part.a, part.n);
    wr16(matrix_b_or_line_step, value);
    wr16(matrix_c_or_turn_added, (u16)-value);
}

/*
 * @routine 7E:56D1 ScenePictureScale
 * WHAT IT DOES: Multiplies a sine or cosine by the turning picture's size.
 * HOW: The product is made without sign and gets the sign back; its two middle bytes are the result.
 * WAITS: no.
 * Entry: part the number, n true when it is negative. Exit: the product.
 */
u16 ScenePictureScale(u16 part, bool n)
{
    u16 value;

    if (n) {
        part = (u16)-part;
    }
    wr16(object_a_scratch, part);
    wr16(object_a_scratch + 2, rd16(view_size));
    SceneMultiply(0x0A00);
    value = rd16(object_a_scratch + 5);
    return n ? (u16)-value : value;
}

/*
 * @routine 7E:56EB ScenePictureSprites
 * WHAT IT DOES: A frame task: draws a fixed group of large sprites at the left edge, line 112.
 * HOW: Hands their description to the sprite routine.
 * WAITS: no.
 * Entry: nothing. Exit: the next free place in the sprite list.
 */
u16 ScenePictureSprites(void)
{
    enum { SPRITES = 0x56FD };

    wr16(sprite_offset_x, 0);
    wr16(sprite_offset_y, 0x0070);
    return SceneDrawLargeParts(SPRITES);
}

/*
 * @routine 7E:576A SceneCopy32
 * WHAT IT DOES: Copies 32 bytes inside the program's bank. Nothing is known to call it.
 * HOW: One block move.
 * WAITS: no.
 * Entry: from and to, places in the bank. Exit: nothing.
 */
void SceneCopy32(u16 from, u16 to)
{
    move_up(AT(0x7E, to), AT(0x7E, from), 32);
}

/*
 * @routine 7E:5777 SceneStarsScatter
 * WHAT IT DOES: Gives all 128 stars a place in space by chance.
 * HOW: Two random bytes across and down, and one of 0 to 127 for the depth.
 * WAITS: no.
 * Entry: a and c go into the first random number. Exit: nothing.
 */
void SceneStarsScatter(u8 a, bool c)
{
    struct r_a8_c random = { a, c };
    u16 star;

    for (star = 0; star != STARS_END; star += 4) {
        random = SceneRandom(random.a, (u8)star, random.c, 0x00);
        wr8(scene_buffer_one + star, random.a);
        random = SceneRandom(random.a, (u8)star, random.c, 0x00);
        wr8(scene_buffer_one + 1 + star, random.a);
        random = SceneRandom(random.a, (u8)star, random.c, 0x00);
        random.a &= 0x7F;
        wr8(star_depths + star, random.a);
        wr16(scene_scratch + 2, star);
        random.c = false;       /* what the compare at the loop's end leaves */
    }
}

/* A star's place across or down over its distance goes to the divider. */
static bool divide_by_depth(u32 place, u8 *depth)
{
    u8 value = rd8(place);
    u16 size = (u16)(value << 8);

    if (value & 0x80) {
        size = (u16)-size;
    }
    wr16(WRDIVL, size);
    *depth = rd8(scene_work_44);
    wr8(WRDIVB, *depth);
    return value & 0x80;
}

/* Half the quotient with the star's sign, from the middle of the screen. */
static u8 screen_place(bool negative, u8 middle, bool *c)
{
    u8 value = rd8(RDDIVL) >> 1;

    if (negative) {
        value = (u8)-value;
    }
    return add8(value, middle, c);
}

/*
 * @routine 7E:579B SceneStarsMove
 * WHAT IT DOES: A frame task: flies all stars on and draws them, each a sprite.
 * HOW: The stars' object holds how fast they move in depth, across and down. One that leaves the depth range
 * at either end gets a new place by chance. Across and down are divided by the depth; one of 16 pictures goes
 * by the depth, and nearer stars have a higher priority, unless the branch for that has been written over.
 * Carries run from sum to sum.
 * WAITS: only as long as the divider needs.
 * Entry: x and c go into the first random number and sum. Exit: the end of the stars in the sprite list.
 */
u16 SceneStarsMove(u8 x, bool c)
{
    enum {
        FAR = 0x7F,
        FIRST_TILE = 0x60, NEAR_TILES = 0x68,
        BRANCH_IF_BELOW = 0x30,
        BEHIND = 0x02, IN_FRONT = 0x32
    };
    struct r_a8_c random;
    u8 depth, value, tile;
    bool lost, negative;
    u16 star = rd16(sprite_list_next);

    do {
        value = rd8(object_b_work_00);
        depth = add8(value, rd8(star_depths + star), &c);
        if (value & 0x80) {
            lost = (depth & 0x80) != 0;
        } else {
            c = depth >= FAR;
            lost = !((u8)(depth - FAR) & 0x80);
        }
        if (lost) {
            random = SceneRandom(depth, x, c, 0x00);
            wr8(scene_buffer_one + star, random.a);
            random = SceneRandom(random.a, x, random.c, 0x00);
            wr8(scene_buffer_one + 1 + star, random.a);
            c = random.c;
        }
        depth &= 0x7F;
        wr8(star_depths + star, depth);
        wr8(scene_work_44, add8(depth, 0x80, &c));
        value = rd8(object_b_work_02);
        wr8(scene_buffer_one + star, add8(value, rd8(scene_buffer_one + star), &c));
        value = rd8(object_b_work_04);
        wr8(scene_buffer_one + 1 + star, add8(value, rd8(scene_buffer_one + 1 + star), &c));

        negative = divide_by_depth(scene_buffer_one + star, &depth);
        tile = (u8)(((depth >> 3) & 0x0F) + FIRST_TILE);
        wr8(sprite_table + 2 + star, tile);
        wr8(sprite_table + star, screen_place(negative, MIDDLE_COLUMN, &c));

        negative = divide_by_depth(scene_buffer_one + 1 + star, &depth);
        value = (u8)(rd8(sprite_table + 2 + star) - NEAR_TILES);
        if (rd8(star_priority_opcode) == BRANCH_IF_BELOW && (value & 0x80)) {
            wr8(sprite_table + 3 + star, IN_FRONT);
        } else {
            wr8(sprite_table + 3 + star, BEHIND);
        }
        wr8(sprite_table + 1 + star, screen_place(negative, MIDDLE_LINE, &c));
        star += 4;
        c = star >= STARS_END;
    } while (star != STARS_END);
    return star;
}

/*
 * @routine 7E:5855 SceneStarsSteer
 * WHAT IT DOES: A frame task: turns the direction the stars fly in into their speeds inward and across.
 * HOW: The sine and the cosine of the stars' angle over 32. The shift takes no care of the sign, but only the
 * low bytes are used after.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneStarsSteer(void)
{
    struct r_a16_c_n part;

    part = SceneSine(rd16(object_b_growing_or_flyer_angle));
    wr16(object_b_work_02, part.a >> 5);
    part = SceneCosine(rd16(object_b_growing_or_flyer_angle));
    wr16(object_b_work_00, part.a >> 5);
}
