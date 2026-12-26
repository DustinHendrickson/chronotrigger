/* The bike race's traffic with the picture memory: the bikes' scaled pictures, the boost gauge and the strip
   across the road, and the main loop's work that makes the scaled pictures. */
#include "ct.h"

enum {
    TO_BE_SCALED = 1,           /* what a bike's picture request says while it waits */
    SCALED = 2,
    STRIP_TILES = 0x13,
    STRIP_PLACE = 0x0B00,
    DOWN_A_COLUMN = 0x02,       /* step of a whole row after each low byte */
    WORD_BY_WORD = 0x80,
    ONE_BYTE_EACH = 0x1800,     /* the transfer: single bytes to the low half */
    TWO_BYTES_EACH = 0x01,
    TO_PICTURE_DATA = 0x18,
    CHANNEL_7 = 0x80,
    REQUEST_BYTES = 14
};

/*
 * @routine 7E:44FE SceneRaceSplitScreen
 * WHAT IT DOES: Moves the line where the race's screen changes from the backdrop to the road, and sends the
 * boost gauge.
 * HOW: The horizon is halved, once down and once up, and put into the three tables that change the screen's
 * registers down the picture.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceSplitScreen(void)
{
    u8 horizon = rd8(horizon_line_or_title_wave);
    u8 upper = horizon >> 1;
    u8 lower = (u8)(upper + (horizon & 1));

    wr8(split_matrix_upper, upper);
    wr8(split_layers_upper, upper);
    wr8(split_scroll_upper, upper);
    wr8(split_matrix_lower, lower);
    wr8(split_layers_lower, lower);
    wr8(split_scroll_lower, lower);
    SceneRaceSendGauge();
}

/*
 * @routine 7E:4643 SceneRaceStripBlank
 * WHAT IT DOES: Fills a strip across the race's road with the road map's first tile, once: it happens shortly
 * before the bikes reach the end of the course.
 * HOW: A vertical blank task that ends itself. The tiles come from a stretch of zeros in the ROM.
 * WAITS: no; it runs in the vertical blank.
 * Entry: s1 the task's place in the list. Exit: true: the task list goes on past the caller.
 */
bool SceneRaceStripBlank(u16 s1)
{
    wr16(A1T7L, 0x0000);
    SceneRaceSendStrip(0xD2, s1);
    return true;
}

/*
 * @routine 7E:464D SceneRaceStripRestore
 * WHAT IT DOES: Puts the strip across the race's road back as it was when the race was set up.
 * HOW: A vertical blank task that ends itself. The tiles were saved behind the program.
 * WAITS: no; it runs in the vertical blank.
 * Entry: s1 the task's place in the list. Exit: true: the task list goes on past the caller.
 */
bool SceneRaceStripRestore(u16 s1)
{
    wr16(A1T7L, VER(0xC995, 0xC8AD));
    SceneRaceSendStrip(0x7E, s1);
    return true;
}

/*
 * @routine 7E:4655 SceneRaceSendStrip
 * WHAT IT DOES: Sends the 19 tiles of the strip across the race's road, then ends the task.
 * HOW: The road's map is written down one of its columns, low bytes only.
 * WAITS: no; it runs in the vertical blank.
 * Entry: bank the bank the tiles lie in, their place already set; s2 the task's place in the list. Exit:
 * nothing.
 */
void SceneRaceSendStrip(u8 bank, u16 s2)
{
    wr8(A1B7, bank);
    wr16(DMAP7, ONE_BYTE_EACH);
    wr8(VMAIN, DOWN_A_COLUMN);
    wr16(VMADDL, STRIP_PLACE);
    wr16(DAS7L, STRIP_TILES);
    wr8(MDMAEN, CHANNEL_7);
    SceneEndBlankTask(s2);
}

/*
 * @routine 7E:51D1 SceneRaceScaleBikes
 * WHAT IT DOES: The main loop's work in the bike race: makes the scaled picture of each bike that has asked
 * for one.
 * HOW: The player's request is looked at first, then the rival's; each is marked as done afterwards.
 * WAITS: only as SceneRaceScaleBike does.
 * Entry: nothing. Exit: the carry of the last compare or of the scaling.
 */
bool SceneRaceScaleBikes(void)
{
    struct r_a16_c done;
    u16 state;
    bool c;

    if (rd16(flight_scroll_y) == TO_BE_SCALED) {
        done = SceneRaceScaleBike(PTR(scene_buffer_two));
        wr16(flight_scroll_y, done.a);
    }
    state = rd16(flight_offset_x);
    c = state >= TO_BE_SCALED;
    if (state == TO_BE_SCALED) {
        done = SceneRaceScaleBike(PTR(rival_request_or_sky_scroll_y));
        c = done.c;
        wr16(flight_offset_x, done.a);
    }
    return c;
}

/*
 * @routine 7E:51F4 SceneRaceScaleBike
 * WHAT IT DOES: Makes one bike's scaled picture in the buffer the vertical blank sends.
 * HOW: The 14 bytes of the request are the scaler's settings. The scaler draws the picture as lines of dots,
 * and the long unrolled loop in work RAM turns them into tiles.
 * WAITS: until the vertical blank has sent the picture made before.
 * Entry: request where the bike's request lies. Exit: a the number for "done"; c the scaler's carry.
 */
struct r_a16_c SceneRaceScaleBike(u16 request)
{
    u16 step;
    bool c;

    move_up(scaler_blocks_or_whirl_turn, AT(0x00, request), REQUEST_BYTES);
    wr16(scaler_target_or_whirl_scroll, 0x0200);
    wr16(scaler_next_or_whirl_row_y, 0x0200);
    step = rd16(scaler_scale);
    wr16(scaler_step, (u16)(step << 1));
    c = SystemScalePicture((step & 0x8000) != 0);
    while (rd16(picture_waits_or_whirl_y) != 0) {
    }
    inc16(picture_waits_or_whirl_y);
    ScenePictureToTiles();
    return (struct r_a16_c){ SCALED, c };
}

/*
 * @routine 7E:5221 SceneRaceSendBikes
 * WHAT IT DOES: Sends a finished bike picture to the sprites' tiles, the player's or the rival's, one a
 * frame.
 * HOW: Each has a place of its own, 2 KB long. Sending frees the buffer for the next picture.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceSendBikes(void)
{
    enum { PLAYER_TILES = 0x4000, RIVAL_TILES = 0x4400, PICTURE_BYTES = 0x0800 };
    u16 tiles;

    if (rd8(player_picture_ready) != 0) {
        wr8(player_picture_ready, 0);
        tiles = PLAYER_TILES;
    } else if (rd8(rival_ready_or_flyer_height) != 0) {
        wr8(rival_ready_or_flyer_height, 0);
        tiles = RIVAL_TILES;
    } else {
        return;
    }
    wr16(VMADDL, tiles);
    wr16(DAS7L, PICTURE_BYTES);
    wr8(DMAP7, TWO_BYTES_EACH);
    wr8(BBAD7, TO_PICTURE_DATA);
    wr16(A1T7L, 0x0C00);
    wr8(A1B7, 0x00);
    wr8(VMAIN, WORD_BY_WORD);
    wr8(MDMAEN, CHANNEL_7);
    wr8(picture_waits_or_whirl_y, 0);
}

/*
 * @routine 7E:5261 SceneRaceSendGauge
 * WHAT IT DOES: Sends the two tiles of the race's boost gauge.
 * HOW: 64 bytes from the tiles in work RAM where the gauge is drawn.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceSendGauge(void)
{
    enum { GAUGE_TILES = 0x5180, GAUGE_BYTES = 0x0040 };

    wr16(VMADDL, GAUGE_TILES);
    wr16(DAS7L, GAUGE_BYTES);
    wr8(DMAP7, TWO_BYTES_EACH);
    wr8(BBAD7, TO_PICTURE_DATA);
    wr16(A1T7L, 0xE100);
    wr8(A1B7, 0x7E);
    wr8(VMAIN, WORD_BY_WORD);
    wr8(MDMAEN, CHANNEL_7);
}
