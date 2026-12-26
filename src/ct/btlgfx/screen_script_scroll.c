/*
 * Full-screen effects of battle, script opcodes: moving the effect's picture. Each script has a
 * place for its layer (the point it is pinned to) and a way it has moved since; the frame's work adds
 * the two. The scroll registers move the screen and not the picture, so a place is stored negated.
 *
 * `kept` is the 16-bit accumulator a routine is entered with; only its high byte counts, which is
 * part of the indexes made from operands.
 */
#include "ct.h"

enum {
    USUAL_HEIGHT = 0x6F,            /* where the first enemy stands for effects drawn to a place */
    WAVE_LINES = 0x350              /* bytes the scroll table of a wave takes, 4 a line, two each */
};

/* An operand of the running opcode, alone or below the accumulator's high byte. */
static u8 operand(u16 n)
{
    return rd8(rd24(screen_script_pointer) + n);
}

static u16 index_operand(u16 kept, u16 n)
{
    return W(HI(kept), operand(n));
}

/* Pins the script's layer to a point: a byte across and a byte down. */
static void pin_layer(u32 across, u32 down)
{
    u16 record = rd16(screen_script_record);

    wr16(script_layer_x + record, (u16)-(rd16(across) & 0x00FF));
    wr16(script_layer_y + record, (u16)-(rd16(down) & 0x00FF));
}

/* Moves the script's layer one way by the distance in the scratch word. */
static void scroll_up(u32 way)
{
    u16 at = rd16(way);

    wr16(way, (u16)(at + rd16(screen_scratch)));
}

static void scroll_back(u32 way)
{
    u16 at = rd16(way);

    wr16(way, (u16)(at - rd16(screen_scratch)));
}

/* The product the hardware has ready, taken with the sign of an angle of 256 to the circle. */
static u8 signed_product(u8 angle)
{
    u8 product = rd8(RDMPYH);

    return (angle & 0x80) ? (u8)-product : product;
}

/*
 * @routine CD:187E BattleGfxScreenSplitLines
 * WHAT IT DOES: Screen script opcode: shifts the lines of the effect's layer sideways, some to the
 * left and some to the right by the same distance.
 * HOW: A positive operand is added to the distance; $FF leaves it as it is; other negative ones set it
 * to 0. The scroll table is the wave table, 32 entries one way and 32 the other.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenSplitLines(u16 kept)
{
    u8 change;
    u16 distance;

    wr8(scroll_builder, 3);
    change = operand(0);
    wr8(battle_bg3_waves, change);
    if (change & 0x80) {
        if (change != 0xFF) {
            wr8(line_split_distance, 0);
        }
        kept = 0;
        change = 0;
    }
    distance = W(HI(kept), change + rd8(line_split_distance));
    wr8(line_split_distance, LO(distance));
    wr16(screen_scratch, distance);
    wr16(screen_scratch + 2, (u16)-distance);
    for (u16 i = 0; i < 0x80; i += 4) {
        wr16(wave_offsets + i, rd16(screen_scratch));
        wr16(wave_offsets + 2 + i, 0);
        wr16(wave_offsets + 128 + i, rd16(screen_scratch + 2));
        wr16(wave_offsets + 130 + i, 0);
    }
    return 0;
}

/*
 * @routine CD:19E5 BattleGfxScreenScatter
 * WHAT IT DOES: Screen script opcode: rolls random distances, or moves the layer by one of them.
 * HOW: With the operand's top bit set six numbers from 0 to 31 are taken from the table of random
 * bytes. Otherwise bits 0, 1 and 3 choose a number for the way across and the one 3 places on for the
 * way down; bit 6 turns both directions round.
 * WAITS: no.
 * Entry: only the high byte of the accumulator, and the carry, which goes into the first random
 * number. Exit: the same high byte, or 0 after a move.
 */
u16 BattleGfxScreenScatter(u16 kept, bool carry)
{
    u8 what = operand(0);
    u16 choice;

    if (what & 0x80) {
        struct r_a8_c roll = { what, carry };

        for (u16 i = 0; i < 6; i++) {
            u16 record;

            roll = BattleGfxScatteredByte(W(HI(kept), roll.a), roll.c);
            record = rd16(screen_script_record);
            roll.a &= 0x1F;
            wr8(script_variables_kept + record + i, roll.a);
        }
        return kept;
    }
    what &= 0x0B;
    choice = W(HI(kept), what + rd8(screen_script_record));
    wr8(screen_scratch, rd8(script_variables_kept + choice));
    if (operand(0) & 0x40) {
        BattleGfxLayerUp();
        wr8(screen_scratch, rd8(script_variables_kept + 3 + choice));
        return BattleGfxLayerLeft();
    }
    BattleGfxLayerDown();
    wr8(screen_scratch, rd8(script_variables_kept + 3 + choice));
    return BattleGfxLayerRight();
}

/*
 * @routine CD:1AEB BattleGfxScreenStartSwing
 * WHAT IT DOES: Screen script opcode: gets the layer ready to bob up and down.
 * HOW: The operand is how many steps a swing has: the step is 65535 over it. The way down so far is
 * kept as the middle.
 * WAITS: no; the division is over by the time its result is read.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenStartSwing(void)
{
    u16 record;

    wr8(WRDIVL, 0xFF);
    wr8(WRDIVH, 0xFF);
    wr8(WRDIVB, operand(0));
    record = rd16(screen_script_record);
    wr16(script_swing_way + record, 0);
    wr16(script_variables_kept + record, 0xFFFF);
    wr16(script_variables_kept + 4 + record, 0xFFFF);
    wr16(script_variables_kept + 6 + record, 0);
    wr16(script_variables_kept + 2 + record, rd16(RDDIVL));
    wr16(script_swing_middle + record, rd16(script_moved_y + record));
    return 0;
}

/*
 * @routine CD:1B9F BattleGfxScreenToEnemyHeight
 * WHAT IT DOES: Screen script opcode: moves the layer up or down to the height of the first enemy.
 * HOW: Effects are drawn for an enemy at one height; the difference is the distance. No operand is
 * read, but the script pointer is not put back for it, so the script holds one.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenToEnemyHeight(u16 kept)
{
    wr16(screen_scratch, W(HI(kept), USUAL_HEIGHT - rd8(fighter_y + 3)));
    return BattleGfxLayerUp();
}

/*
 * @routine CD:1C32 BattleGfxScreenPinToTarget
 * WHAT IT DOES: Screen script opcode: pins the layer to one of the points of the action.
 * HOW: The operand is the point's number; it runs on into the routine that does it.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenPinToTarget(u16 kept)
{
    return BattleGfxPinLayerToTarget(index_operand(kept, 0));
}

/*
 * @routine CD:1C34 BattleGfxPinLayerToTarget
 * WHAT IT DOES: Pins the running script's layer to one of the points of the action.
 * HOW: The first two points are kept on the screen before that.
 * WAITS: no.
 * Entry: the point's number. Exit: 0.
 */
u16 BattleGfxPinLayerToTarget(u16 point)
{
    u16 at = W(HI(point), LO(point) << 1);

    BattleGfxKeepFirstPairOnScreen();
    pin_layer(action_points + at, action_points + 1 + at);
    return 0;
}

/*
 * @routine CD:1C63 BattleGfxScreenCircleTarget
 * WHAT IT DOES: Screen script opcode: lets the layer go round the first point of the action.
 * HOW: The layer is pinned to the point, whose place becomes the middle. The operand chooses the size
 * of the path.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenCircleTarget(void)
{
    u16 kept = BattleGfxPinLayerToTarget(0);
    u16 record = rd16(screen_script_record);
    u8 down;

    wr8(screen_scratch + 8, (u8)-rd8(script_layer_x + record));
    down = (u8)-rd8(script_layer_y + record);
    wr8(screen_scratch + 9, down);
    return BattleGfxCirclePathSizes(W(HI(kept), down));
}

/*
 * @routine CD:1C7B BattleGfxScreenSpiral
 * WHAT IT DOES: Screen script opcode: lets the layer wander round the middle of the screen, in wider
 * and wider rounds, and on the far side every other frame.
 * HOW: The four sizes of the path are one counter, which goes up every fourth frame. Operand 0 has
 * them replaced at once by a fixed set. On odd frames the place is turned over in both directions.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenSpiral(u16 kept)
{
    u8 size;

    wr8(screen_scratch + 8, 0x80);
    wr8(screen_scratch + 9, 0x87);
    if ((rd8(battle_frame_count) & 0x03) == 0) {
        inc8(spiral_count);
    }
    size = rd8(spiral_count);
    wr8(screen_scratch + 4, size);
    wr8(screen_scratch + 5, size);
    wr8(screen_scratch + 7, size);
    wr8(screen_scratch + 6, (u8)(size << 1));
    if (operand(0) == 0) {
        BattleGfxCirclePathSizes(W(HI(kept), 0));
    } else {
        BattleGfxCirclePathStep();
    }
    if (rd8(battle_frame_count) & 0x01) {
        u16 record = rd16(screen_script_record);

        wr8(script_layer_y + record, (u8)-rd8(script_layer_y + record));
        wr8(script_layer_x + record, (u8)-rd8(script_layer_x + record));
    }
    return 0;
}

/*
 * @routine CD:1CBF BattleGfxCirclePathSizes
 * WHAT IT DOES: Fetches the sizes of the path a layer goes round on, and takes the next step on it.
 * HOW: The operand of the running opcode is the number of a set of four bytes. Runs on into the step.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxCirclePathSizes(u16 kept)
{
    u16 set = W(HI(kept), operand(0) << 2);

    wr16(screen_scratch + 4, rd16(path_circle_sizes + set));
    wr16(screen_scratch + 6, rd16(path_circle_sizes + 2 + set));
    return BattleGfxCirclePathStep();
}

/*
 * @routine CD:1CD5 BattleGfxCirclePathStep
 * WHAT IT DOES: Takes the script's layer one step along a winding path round a point.
 * HOW: Three angles of the script go round at different speeds. A cosine of the first and one of the
 * third add up to the way across, a sine of the first and one of the second to the way down.
 * WAITS: no.
 * Entry: the sizes and the middle in the scratch bytes. Exit: 0.
 */
u16 BattleGfxCirclePathStep(void)
{
    u16 record = rd16(screen_script_record);
    u8 size, part;

    wr8(script_variables_kept + 7 + record, (u8)(rd8(script_variables_kept + 7 + record) + 6));
    wr8(script_variables_kept + 6 + record, (u8)(rd8(script_variables_kept + 6 + record) + 5));
    wr8(script_variables_kept + 5 + record, (u8)(rd8(script_variables_kept + 5 + record) + 2));

    record = rd8(screen_script_record);
    size = rd8(screen_scratch + 4);
    wr8(screen_scratch, BattleGfxEffectCosineTimes(rd8(script_variables_kept + 5 + record), size));
    record = rd8(screen_script_record);
    size = rd8(screen_scratch + 5);
    wr8(screen_scratch + 2, BattleGfxEffectSineTimes(rd8(script_variables_kept + 5 + record), size));

    record = rd8(screen_script_record);
    size = rd8(screen_scratch + 6);
    part = BattleGfxEffectCosineTimes(rd8(script_variables_kept + 7 + record), size);
    record = rd8(screen_script_record);
    part += rd8(screen_scratch + 8);
    part += rd8(screen_scratch);
    wr16(script_layer_x + record, (u16)-part);

    record = rd8(screen_script_record);
    size = rd8(screen_scratch + 7);
    part = BattleGfxEffectSineTimes(rd8(script_variables_kept + 6 + record), size);
    record = rd8(screen_script_record);
    part += rd8(screen_scratch + 9);
    part += rd8(screen_scratch + 2);
    wr16(script_layer_y + record, (u16)-part);
    return 0;
}

/*
 * @routine CD:1D98 BattleGfxScreenShake
 * WHAT IT DOES: Screen script opcode: starts or ends a shaking of the backgrounds.
 * HOW: With the top bit of the first operand set it ends. Otherwise there are, for the way across and
 * then for the way down, the strength to begin with, the strength to come to and the frames
 * between two changes of it, and last the bits that say which background shakes which way. A way with
 * both strengths 0 stays off. There are always 8 operands.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenShake(void)
{
    if (!(operand(0) & 0x80)) {
        u8 used;

        wr8(shake_x_count, 0);
        wr8(shake_x_fade_count, 0);
        wr8(shake_y_count, 0);
        wr8(shake_y_fade_count, 0);
        wr8(shake_x_period, 1);
        wr8(shake_y_period, 1);
        wr8(shake_x_strength, operand(1));
        wr8(shake_x_goal, operand(2));
        wr8(shake_x_fade_period, operand(3));
        wr8(shake_y_strength, operand(4));
        wr8(shake_y_goal, operand(5));
        wr8(shake_y_fade_period, operand(6));
        wr8(shake_layers, operand(7));
        used = rd8(shake_x_strength);
        used |= rd8(shake_x_goal);
        wr8(shake_x_on, used);
        used = rd8(shake_y_strength);
        used |= rd8(shake_y_goal);
        wr8(shake_y_on, used);
    } else {
        wr8(shake_x_on, 0);
        wr8(shake_y_on, 0);
        wr8(shake_layers, 0);
    }
    wr16(screen_script_pointer, (u16)(rd16(screen_script_pointer) + 7));
    return 0;
}

/*
 * @routine CD:1FA0 BattleGfxScreenPinToTriangle
 * WHAT IT DOES: Screen script opcode: pins the layer to the middle of a triangle.
 * HOW: The operand is the triangle, whose middle is worked out first.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenPinToTriangle(u16 kept)
{
    u16 triangle;

    kept = BattleGfxScreenTriangleMiddle(kept);
    triangle = index_operand(kept, 0);
    pin_layer(triangle_x + triangle, triangle_y + triangle);
    return 0;
}

/*
 * @routine CD:1FC8 BattleGfxScreenRipple
 * WHAT IT DOES: Screen script opcode: lets the picture ripple like something seen through water.
 * HOW: Fills a scroll table for 212 lines, two lines an entry. The way across is a sine that goes a
 * step on each entry and starts at the frame counter; the way down is a slower and flatter one, added
 * to the place the layer has. The operand is read and not used.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenRipple(void)
{
    u8 frame;
    u16 place;

    wr8(screen_scratch, operand(0));
    place = rd16(script_layer_y);
    wr16(screen_scratch + 4, (u16)(place + rd16(script_moved_y)));
    frame = rd8(battle_frame_count);
    wr16(screen_scratch, frame);
    wr16(screen_scratch + 2, (u8)(frame << 2));
    for (u16 line = 0; line != WAVE_LINES; line += 8) {
        struct r_a16_c down;
        u8 angle = rd8(screen_scratch + 2);
        u8 across;

        wr8(WRMPYA, rd8(sine_sizes + angle));
        wr8(WRMPYB, 0x32);
        across = signed_product(angle);
        down = BattleGfxRippleAcross(across, line, (across & 0x80) != 0);
        BattleGfxRippleDown(W(HI(down.a), signed_product(down.c ? 0x80 : 0)), line);
        inc8(screen_scratch);
        inc8(screen_scratch + 2);
    }
    return 0;
}

/*
 * @routine CD:204B BattleGfxRippleAcross
 * WHAT IT DOES: Puts the way across of the ripple into two lines of the scroll table, and starts the
 * multiplication for the way down.
 * HOW: The byte is widened with its sign. The sine is a table of sizes; its sign is that of the angle.
 * WAITS: no; the caller reads the product.
 * Entry: the way across, the lines' place in the table, whether the way is negative. Exit: the
 * accumulator, of which only the high byte counts, and whether the product must be negated.
 */
struct r_a16_c BattleGfxRippleAcross(u16 across, u16 line, bool negative)
{
    struct r_a16_c result = { 0, false };
    u8 angle;

    if (negative) {
        across |= 0xFF00;
        wr16(line_table_one_lead + line, across);
        wr16(line_table_one + line, across);
    } else {
        wr16(line_table_one_lead + line, across);
        wr16(line_table_one + line, across);
        result.a = across & 0xFF00;
    }
    angle = rd8(screen_scratch);
    wr8(WRMPYA, rd8(sine_sizes + (result.a | angle)));
    wr8(WRMPYB, 0x0F);
    result.c = (angle & 0x80) != 0;
    return result;
}

/*
 * @routine CD:20B1 BattleGfxRippleDown
 * WHAT IT DOES: Puts the way down of the ripple into two lines of the scroll table.
 * HOW: 32 more than the ripple, widened with its sign, plus the place the layer has.
 * WAITS: no.
 * Entry: the way down, the lines' place in the table. Exit: nothing.
 */
void BattleGfxRippleDown(u16 down, u16 line)
{
    down = W(HI(down), LO(down) + 0x20);
    if (down & 0x80) {
        down |= 0xFF00;
    }
    down += rd16(screen_scratch + 4);
    wr16(line_table_one_lead + 2 + line, down);
    wr16(line_table_one + 2 + line, down);
}

/* One entry of the wave table: a word, widened with its sign. */
static void wave_entry(u32 place, u8 across)
{
    wr8(place, across);
    wr8(place + 1, (across & 0x80) ? 0xFF : 0x00);
}

/* A wave of the strength in the scratch byte: entries of 4 bytes from the current angle on. */
static void fill_wave(u8 angle_step, u8 bytes)
{
    u8 angle = rd8(wave_angle);
    u8 at = 0;

    do {
        wr8(WRMPYA, rd8(sine_sizes + angle));
        wr8(WRMPYB, rd8(screen_scratch));
        wave_entry(wave_offsets + at, signed_product(angle));
        angle += angle_step;
        at += 4;
    } while (at != bytes);
}

/* The next bit of the operand decides whether a background takes part in the wave. */
static void wave_switch(u32 place, bool on)
{
    wr8(place, (u8)(rd8(place) << 1 | on));
}

/*
 * @routine CD:253B BattleGfxScreenWave
 * WHAT IT DOES: Screen script opcode: lets backgrounds sway in waves that run along the lines.
 * HOW: Operands: which backgrounds (bits 5 to 7) and how often the wave moves on (a mask for the frame
 * counter), the strength, the speed. The top bit of the speed asks for a full table of 64 entries for
 * the way of the third background's scroll table; without it there are 32 entries with steps twice
 * as large. The first background stays still in a battle with a special enemy of the first kind.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenWave(void)
{
    u8 speed, frame, which;

    wr8(screen_scratch, operand(1));
    wr8(screen_scratch + 2, operand(0) & 0x1F);
    speed = operand(2);
    if (speed & 0x80) {
        wr8(screen_scratch + 4, speed & 0x7F);
        frame = rd8(battle_frame_count);
        if ((frame & rd8(screen_scratch + 2)) == 0) {
            u8 angle = rd8(wave_angle);

            wr8(wave_angle, (u8)(angle + rd8(screen_scratch + 4)));
        }
        fill_wave(4, 0);
        wr8(scroll_builder, 3);
    } else {
        frame = rd8(battle_frame_count);
        if ((frame & rd8(screen_scratch + 2)) == 0) {
            u8 angle = rd8(wave_angle);

            wr8(wave_angle, (u8)(angle + operand(2)));
        }
        fill_wave(8, 0x80);
        wr8(scroll_builder, 2);
    }
    wr16(battle_bg1_waves, 0);
    wr16(battle_bg2_waves, 0);
    wr16(battle_bg3_waves, 0);
    which = operand(0);
    wave_switch(battle_bg3_waves, (which & 0x80) != 0);
    wave_switch(battle_bg2_waves, (which & 0x40) != 0);
    wave_switch(battle_bg1_waves, (which & 0x20) != 0);
    wr16(screen_script_pointer, (u16)(rd16(screen_script_pointer) + 2));
    if ((rd8(special_enemy_kind) & 0x7F) == 1) {
        wr16(battle_bg1_waves, 0);
    }
    return 0;
}

/*
 * @routine CD:2DD6 BattleGfxScreenMoveLayer
 * WHAT IT DOES: Screen script opcode: moves the script's layer in one of eight directions.
 * HOW: Bits 0 to 4 of the operand are the distance less 1, bits 5 to 7 the direction.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenMoveLayer(u16 kept)
{
    wr16(screen_scratch, W(HI(kept), (operand(0) & 0x1F) + 1));
    return BattleGfxMoveLayerWay(W(HI(kept), (operand(0) & 0xE0) >> 4));
}

/*
 * @routine CD:2DFA BattleGfxLayerUpRight
 * WHAT IT DOES: Moves the script's layer up and to the right.
 * HOW: The scroll down goes up, the scroll across goes down.
 * WAITS: no.
 * Entry: the distance in a scratch word. Exit: 0.
 */
u16 BattleGfxLayerUpRight(void)
{
    u16 record = rd16(screen_script_record);

    scroll_up(script_moved_y + record);
    scroll_back(script_moved_x + record);
    return 0;
}

/*
 * @routine CD:2E13 BattleGfxLayerUp
 * WHAT IT DOES: Moves the script's layer up.
 * HOW: The distance is added to the scroll down.
 * WAITS: no.
 * Entry: the distance in a scratch word. Exit: 0.
 */
u16 BattleGfxLayerUp(void)
{
    scroll_up(script_moved_y + rd16(screen_script_record));
    return 0;
}

/*
 * @routine CD:2E23 BattleGfxLayerUpLeft
 * WHAT IT DOES: Moves the script's layer up and to the left.
 * HOW: The distance is added to both scrolls.
 * WAITS: no.
 * Entry: the distance in a scratch word. Exit: 0.
 */
u16 BattleGfxLayerUpLeft(void)
{
    u16 record = rd16(screen_script_record);

    scroll_up(script_moved_y + record);
    scroll_up(script_moved_x + record);
    return 0;
}

/*
 * @routine CD:2E3C BattleGfxLayerRight
 * WHAT IT DOES: Moves the script's layer to the right.
 * HOW: The distance is taken from the scroll across.
 * WAITS: no.
 * Entry: the distance in a scratch word. Exit: 0.
 */
u16 BattleGfxLayerRight(void)
{
    scroll_back(script_moved_x + rd16(screen_script_record));
    return 0;
}

/*
 * @routine CD:2E4D BattleGfxLayerLeft
 * WHAT IT DOES: Moves the script's layer to the left.
 * HOW: The distance is added to the scroll across.
 * WAITS: no.
 * Entry: the distance in a scratch word. Exit: 0.
 */
u16 BattleGfxLayerLeft(void)
{
    scroll_up(script_moved_x + rd16(screen_script_record));
    return 0;
}

/*
 * @routine CD:2E5E BattleGfxLayerDownRight
 * WHAT IT DOES: Moves the script's layer down and to the right.
 * HOW: The distance is taken from both scrolls.
 * WAITS: no.
 * Entry: the distance in a scratch word. Exit: 0.
 */
u16 BattleGfxLayerDownRight(void)
{
    u16 record = rd16(screen_script_record);

    scroll_back(script_moved_y + record);
    scroll_back(script_moved_x + record);
    return 0;
}

/*
 * @routine CD:2E78 BattleGfxLayerDown
 * WHAT IT DOES: Moves the script's layer down.
 * HOW: The distance is taken from the scroll down.
 * WAITS: no.
 * Entry: the distance in a scratch word. Exit: 0.
 */
u16 BattleGfxLayerDown(void)
{
    scroll_back(script_moved_y + rd16(screen_script_record));
    return 0;
}

/*
 * @routine CD:2E89 BattleGfxLayerDownLeft
 * WHAT IT DOES: Moves the script's layer down and to the left.
 * HOW: The scroll across goes up, the scroll down goes down.
 * WAITS: no.
 * Entry: the distance in a scratch word. Exit: 0.
 */
u16 BattleGfxLayerDownLeft(void)
{
    u16 record = rd16(screen_script_record);

    scroll_up(script_moved_x + record);
    scroll_back(script_moved_y + record);
    return 0;
}
