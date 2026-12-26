/*
 * Effects that shift the picture's layer line by line, and the script's own moves of that layer.
 *
 * Two tables, one for even and one for odd frames, hold four bytes for each line. Here they are two words:
 * how far the layer is scrolled across and down on that line. The first of the two is the one written.
 */
#include "ct.h"

enum { LINE_BYTES = 4, TABLE_END = 0x0350 };

/* The hardware's product of a sine and a size is begun; true when the sine counts as negative. The table has
   sizes without a sign, and the angle's top bit is the sign. */
static bool begin_sine(u8 angle, u32 size)
{
    wr8(WRMPYA, rd8(sine_sizes + angle));
    wr8(WRMPYB, rd8(size));
    return (angle & 0x80) != 0;
}

/* A way as a word: a byte whose top bit is the sign n. */
static u16 signed_way(u16 a, bool n)
{
    return n ? a | 0xFF00 : a;
}

/* The high byte of the product, turned round for a negative sine. */
static u8 read_way(bool negative)
{
    u8 way = rd8(RDMPYH);

    return negative ? (u8)-way : way;
}

static bool top_bit(u8 v)
{
    return (v & 0x80) != 0;
}

/* The script's operand makes the wave smaller each frame; the two sizes are what is left of 96. */
static u8 shrink_wave(void)
{
    u8 gone = rd8(window_wave_count);
    u8 left;

    gone = (u8)(gone + rd8(rd24(screen_script_pointer)));
    wr8(window_wave_count, gone);
    left = (u8)(0x60 - rd8(window_wave_count));
    wr8(screen_scratch + 6, left);
    return left;
}

/* The layer's own place, which every line's way is added to. */
static void find_layer(void)
{
    u16 place = rd16(script_layer_x);

    wr16(screen_scratch + 10, (u16)(place + rd16(script_moved_x)));
    place = rd16(script_layer_y);
    wr16(screen_scratch + 12, (u16)(place + rd16(script_moved_y)));
}

/* Goes down the picture two lines at a time. The way across comes from one angle and the way down from
   another; both go on by one each time. `across` stores the first and begins the second. */
static void make_wave(struct r_a16_c (*across)(u16 a, u16 y, bool n))
{
    struct r_a16_c begun;
    u16 line;
    bool negative;
    u8 way;

    for (line = 0; line != TABLE_END; line += 2 * LINE_BYTES) {
        negative = begin_sine(rd8(screen_scratch + 2), screen_scratch + 6);
        way = read_way(negative);
        begun = across(way, line, top_bit(way));
        way = read_way(begun.c);
        BattleGfxPutLineDown((u16)((begun.a & 0xFF00) | way), line, top_bit(way));
        inc8(screen_scratch);
        inc8(screen_scratch + 2);
    }
}

/*
 * @routine D1:EEA5 BattleGfxSmearLines
 * WHAT IT DOES: Smears the picture's layer upwards from a line that rises by one each frame: every line above
 * shows the row of that line.
 * HOW: The scroll places down count up from 0, from that line to the top.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: a, high byte 0.
 */
u16 BattleGfxSmearLines(u16 a)
{
    enum { LAST_LINE = 0xC0 };
    u8 line = (u8)(LAST_LINE - rd8(window_wave_count));
    u16 at = (u16)(((a & 0xFF00) | line) << 2);
    u16 place = 0;

    while (!(at & 0x8000)) {
        wr16(line_table_one_lead + 2 + at, place);
        place++;
        at -= LINE_BYTES;
    }
    inc16(window_wave_count);
    return 0;
}

/*
 * @routine D1:EEC4 BattleGfxWaveOverLines
 * WHAT IT DOES: Waves the picture's layer about places across that each line has for itself, the wave getting
 * smaller.
 * HOW: The angles begin at four times and twice the frame's number. The way down is half as big as the way
 * across.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the script's operand, how much smaller. Exit: a, high byte 0.
 */
u16 BattleGfxWaveOverLines(u16 a)
{
    u16 high = a & 0xFF00;
    u8 angle;

    wr8(screen_scratch + 8, shrink_wave() >> 1);
    angle = (u8)(rd8(battle_frame_count) << 2);
    wr16(screen_scratch, high | angle);
    angle = (u8)(rd8(battle_frame_count) << 1);
    wr16(screen_scratch + 2, high | angle);
    find_layer();
    make_wave(BattleGfxPutLineOver);
    return 0;
}

/*
 * @routine D1:EF63 BattleGfxPutLineOver
 * WHAT IT DOES: Stores a line's way across, added to the line's own place, and begins the sum for the way
 * down.
 * HOW: The place goes to this line and the one after it.
 * WAITS: no.
 * Entry: a, the way; y, the line's offset; n, whether the way is negative. Exit: a, high byte 0; c, whether
 * the second sine is negative.
 */
struct r_a16_c BattleGfxPutLineOver(u16 a, u16 y, bool n)
{
    u16 place = signed_way(a, n);
    bool negative;

    place = (u16)(place + rd16(line_drifts + y));
    wr16(line_table_one_lead + y, place);
    wr16(line_table_one + y, place);
    negative = begin_sine(rd8(screen_scratch), screen_scratch + 8);
    return (struct r_a16_c){ 0, negative };
}

/*
 * @routine D1:EFD0 BattleGfxWaveOwnClock
 * WHAT IT DOES: Waves the picture's layer, from a fixed angle at the effect's first frame on, the wave
 * getting smaller.
 * HOW: The angles are twice and four times a count of the effect's own, which begins 168 on. Then the common
 * wave.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the script's operand, how much smaller. Exit: a, high byte 0.
 */
u16 BattleGfxWaveOwnClock(u16 a)
{
    u16 high = a & 0xFF00;
    u8 angle = (u8)((u8)(rd8(window_wave_count + 1) + 0xA8) << 1);

    wr16(screen_scratch + 2, high | angle);
    angle = (u8)(angle << 1);
    wr16(screen_scratch, high | angle);
    inc8(window_wave_count + 1);
    return BattleGfxWaveWhole();
}

/*
 * @routine D1:EFE3 BattleGfxWaveByFrame
 * WHAT IT DOES: Waves the picture's layer, the wave getting smaller.
 * HOW: The angles are twice and four times the frame's number. Then the common wave.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the script's operand, how much smaller. Exit: a, high byte 0.
 */
u16 BattleGfxWaveByFrame(u16 a)
{
    u16 high = a & 0xFF00;
    u8 angle = (u8)(rd8(battle_frame_count) << 1);

    wr16(screen_scratch + 2, high | angle);
    angle = (u8)(angle << 1);
    wr16(screen_scratch, high | angle);
    return BattleGfxWaveWhole();
}

/*
 * @routine D1:EFED BattleGfxWaveWhole
 * WHAT IT DOES: Waves the picture's layer about its own place, across and down by the same size.
 * HOW: The size is what is left of 96 after the script's operand was taken away once more.
 * WAITS: no.
 * Entry: the two angles in scratch; the script's operand. Exit: a, high byte 0.
 */
u16 BattleGfxWaveWhole(void)
{
    wr8(screen_scratch + 8, shrink_wave());
    find_layer();
    make_wave(BattleGfxPutLineAcross);
    return 0;
}

/*
 * @routine D1:F07E BattleGfxPutLineAcross
 * WHAT IT DOES: Stores a line's way across, added to the layer's place, and begins the sum for the way down.
 * HOW: The place goes to this line and the one after it.
 * WAITS: no.
 * Entry: a, the way; y, the line's offset; n, whether the way is negative. Exit: a, high byte 0; c, whether
 * the second sine is negative.
 */
struct r_a16_c BattleGfxPutLineAcross(u16 a, u16 y, bool n)
{
    u16 place = signed_way(a, n);
    bool negative;

    place = (u16)(place + rd16(screen_scratch + 10));
    wr16(line_table_one_lead + y, place);
    wr16(line_table_one + y, place);
    negative = begin_sine(rd8(screen_scratch), screen_scratch + 8);
    return (struct r_a16_c){ 0, negative };
}

/*
 * @routine D1:F0E9 BattleGfxPutLineDown
 * WHAT IT DOES: Stores a line's way down, added to the layer's place.
 * HOW: The place goes to this line and the one after it.
 * WAITS: no.
 * Entry: a, the way; y, the line's offset; n, whether the way is negative. Exit: nothing.
 */
void BattleGfxPutLineDown(u16 a, u16 y, bool n)
{
    u16 place = signed_way(a, n);

    place = (u16)(place + rd16(screen_scratch + 12));
    wr16(line_table_one_lead + 2 + y, place);
    wr16(line_table_one + 2 + y, place);
}

/* Adds a wave to the two edges of a window on one line. The carry goes on from sum to sum. */
static void bend_edges(u32 left, u32 wave, bool *carry)
{
    u8 edge = rd8(left);

    wr8(left, add8(edge, rd8(wave), carry));
    edge = rd8(left + 1);
    wr8(left + 1, add8(edge, rd8(wave), carry));
}

/*
 * @routine D1:F108 BattleGfxBendWindows
 * WHAT IT DOES: Bends the edges of both windows in the middle of the picture, lines 48 to 175, with a wave.
 * HOW: Both halves of the stretch get the same 64 values. The frame's number says which of the two tables.
 * The second window's wave is 64 bytes on for one table and 32 for the other. The carry is never cleared, so
 * an edge can be one further on after a sum that ran over.
 * WAITS: no.
 * Entry: c, the first carry. Exit: nothing.
 */
void BattleGfxBendWindows(bool c)
{
    enum { WAVE_LINES = 0x40 };
    u16 line;
    u16 at;

    if ((rd8(battle_frame_count) & 0x01) != 0) {
        for (line = 0; line != WAVE_LINES; line++) {
            at = line * LINE_BYTES;
            bend_edges(line_table_two + 192 + at, DP(wave_offsets, line), &c);
            bend_edges(line_table_two + 194 + at, DP(wave_offsets + 64, line), &c);
            bend_edges(line_table_two + 448 + at, DP(wave_offsets, line), &c);
            bend_edges(line_table_two + 450 + at, DP(wave_offsets + 64, line), &c);
        }
    } else {
        for (line = 0; line != WAVE_LINES; line++) {
            at = line * LINE_BYTES;
            bend_edges(line_table_one + 192 + at, DP(wave_offsets, line), &c);
            bend_edges(line_table_one + 194 + at, DP(wave_offsets + 32, line), &c);
            bend_edges(line_table_one + 448 + at, DP(wave_offsets, line), &c);
            bend_edges(line_table_one + 450 + at, DP(wave_offsets + 32, line), &c);
        }
    }
}

/*
 * @routine D1:F474 BattleGfxChance
 * WHAT IT DOES: A number by chance that differs from frame to frame.
 * HOW: A table entry by the given number and the frame's.
 * WAITS: no.
 * Entry: a, any number, high byte used (0 in use); c, one more. Exit: the number.
 */
u8 BattleGfxChance(u16 a, bool c)
{
    u8 at = add8(LO(a), rd8(battle_frame_count), &c);

    return rd8(random_numbers + (u16)((a & 0xFF00) | at));
}

/*
 * @routine D1:F47C BattleGfxScreenJitter
 * WHAT IT DOES: The script's command that puts the layer at a place near a given one, by chance, across and
 * down.
 * HOW: Three operands: the place across, the place down, and which bits of the chance numbers count. The
 * layer is scrolled the other way, so the numbers are made negative.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); c, goes into the first chance number. Exit: a, high byte 0; the
 * script's pointer two operands on.
 */
u16 BattleGfxScreenJitter(u16 a, bool c)
{
    u16 high = a & 0xFF00;
    u8 mask = rd8(rd24(screen_script_pointer) + 2);
    u8 way;
    u16 script;
    u16 place;

    wr8(screen_scratch + 4, mask);
    way = BattleGfxChance(high | mask, c);
    way &= rd8(screen_scratch + 4);
    c = false;
    way = add8(way, rd8(rd24(screen_script_pointer)), &c);
    wr8(screen_scratch, way);
    way = BattleGfxChance(high | way, c);
    way &= rd8(screen_scratch + 4);
    way = (u8)(way + rd8(rd24(screen_script_pointer) + 1));
    wr8(screen_scratch + 2, way);

    script = rd16(screen_script_record);
    place = rd16(screen_scratch) & 0x00FF;
    wr16(script_layer_x + script, (u16)-place);
    place = rd16(screen_scratch + 2) & 0x00FF;
    wr16(script_layer_y + script, (u16)-place);
    wr16(screen_script_pointer, (u16)(rd16(screen_script_pointer) + 2));
    return 0;
}

/*
 * @routine D1:F559 BattleGfxScreenSwayDown
 * WHAT IT DOES: One frame of the layer's swaying up and down: its speed goes up and down by turns.
 * HOW: The speed is a fraction of a point; while it grows its way is taken from the place, while it shrinks
 * the way is added. When it would run over, or below 0, it turns round. The second script's layer goes the
 * other way.
 * WAITS: no.
 * Entry: the script's record in scratch. Exit: a, high byte 0.
 */
u16 BattleGfxScreenSwayDown(void)
{
    enum { SECOND_SCRIPT = 0x10 };
    u16 script = rd16(screen_script_record);
    u16 speed;
    u16 change;
    u16 place;
    bool carry;

    if (rd8(script_swing_way + script) != 0) {
        speed = rd16(script_variables_kept + script);
        change = rd16(script_variables_kept + 2 + script);
        carry = false;
        speed = add16(speed, change, &carry);
        if (carry) {
            wr16(script_swing_way + script, 0);
        } else {
            wr16(script_variables_kept + script, speed);
        }
        carry = true;
        place = rd16(script_variables_kept + 4 + script);
        wr16(script_variables_kept + 4 + script, sub16(place, rd16(script_variables_kept + script), &carry));
        place = rd16(script_variables_kept + 6 + script);
        wr16(script_variables_kept + 6 + script, sub16(place, 0, &carry));
    } else {
        speed = rd16(script_variables_kept + script);
        change = rd16(script_variables_kept + 2 + script);
        if (speed < change) {
            inc16(script_swing_way + script);
        } else {
            wr16(script_variables_kept + script, (u16)(speed - change));
        }
        carry = false;
        place = rd16(script_variables_kept + 4 + script);
        wr16(script_variables_kept + 4 + script, add16(place, rd16(script_variables_kept + script), &carry));
        place = rd16(script_variables_kept + 6 + script);
        wr16(script_variables_kept + 6 + script, add16(place, 0, &carry));
    }

    place = rd16(script_swing_middle + script);
    if (script == SECOND_SCRIPT) {
        place = (u16)(place - rd16(script_variables_kept + 6 + script));
    } else {
        place = (u16)(place + rd16(script_variables_kept + 6 + script));
    }
    wr16(script_moved_y + script, place);
    return 0;
}
