/*
 * What the flight through the tunnel of light is made of: its registers and interrupts, the ground, the
 * star, the colours, the round window's edges and the lists that the line tables read.
 */
#include "ct.h"

enum {
    FIELD_RAM_KEPT = 0x0200, /* bytes of the field's work RAM that the tunnel uses for its ground */
    TABLES_BANK = 0x7F,
    CHANNEL_0 = 0x01
};

/* The field's moving colours stand still during the flight: the tunnel keeps other things in their slots. */
enum {
    MIDDLE_ACROSS = round_window_middle_across, /* the round window's middle */
    MIDDLE_LINE = palette_slot_first,
    RADIUS = palette_slot_step,
    WINDOW_TURN = palette_slot_clock,  /* bit 0: which list of the window's edges is being made */
    DOT_SET = palette_slot_frames,      /* for each of a line's eight dots the bit, and the byte without it */
    DOT_CLEAR = palette_slots_rest + 1
};

/* The port of work RAM: where the next byte goes. */
static void set_port(u32 place)
{
    wr16(WMADDL, PTR(place));
    wr8(WMADDH, BANK(place));
}

/*
 * @routine FD:EAA6 FieldTunnelKeepRam
 * WHAT IT DOES: Puts aside the first 512 bytes of the second bank of work RAM, where the events keep their
 * memory, before the tunnel's ground is built there.
 * HOW: A byte at a time.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelKeepRam(void)
{
    u16 i = rd16(effect_zero);

    do {
        wr8(event_memory_kept + i, rd8(story_progress + i));
    } while (++i != FIELD_RAM_KEPT);
}

/*
 * @routine FD:EAB7 FieldTunnelGiveBackRam
 * WHAT IT DOES: Puts the events' memory back after the flight.
 * HOW: A byte at a time.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelGiveBackRam(void)
{
    u16 i = rd16(effect_zero);

    do {
        wr8(story_progress + i, rd8(event_memory_kept + i));
    } while (++i != FIELD_RAM_KEPT);
}

/*
 * @routine FD:EAC8 FieldTunnelScreenOff
 * WHAT IT DOES: Ends the flight's picture: no copies, a dark picture, no interrupts.
 * HOW: The registers one after the other.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelScreenOff(void)
{
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, 0x80);
    wr8(NMITIMEN, 0);
}

/*
 * @routine FD:EADA FieldTunnelScreenOn
 * WHAT IT DOES: Switches the vertical blank's interrupt and the reading of the pads on.
 * HOW: Waits for a blank first. The picture stays black until the interrupt sets the brightness.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelScreenOn(void)
{
    enum { BLANK_AND_PADS = 0x81 };

    while (!(rd8(RDNMI) & 0x80)) {
    }
    wr8(NMITIMEN, BLANK_AND_PADS);
    wr8(INIDISP, 0);
}

/*
 * @routine FD:EAEB FieldTunnelNextFrame
 * WHAT IT DOES: Waits for the next frame of the flight.
 * HOW: Clears a mark that the interrupt of the vertical blank sets.
 * WAITS: for the interrupt of the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelNextFrame(void)
{
    wr8(tunnel_frame_passed, 0);
    while (rd8(tunnel_frame_passed) == 0) {
    }
    wr8(tunnel_frame_passed, 0);
}

/*
 * @routine FD:EAF4 FieldTunnelSetInterrupts
 * WHAT IT DOES: Leads both interrupts to the tunnel's own routines.
 * HOW: Writes two long jumps into the places in work RAM that every interrupt passes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelSetInterrupts(void)
{
    enum { LONG_JUMP = 0x5C, PROGRAM_BANK = 0xFD, VBLANK = 0xDE15, IRQ = 0xDE87 };

    wr8(blank_interrupt_jump, LONG_JUMP);
    wr8(line_interrupt_jump, LONG_JUMP);
    wr16(blank_interrupt_jump + 1, VBLANK);
    wr8(blank_interrupt_jump + 3, PROGRAM_BANK);
    wr16(line_interrupt_jump + 1, IRQ);
    wr8(line_interrupt_jump + 3, PROGRAM_BANK);
}

/*
 * @routine FD:EB13 FieldTunnelSetRegisters
 * WHAT IT DOES: Sets up the picture for the tunnel: mode 7 with sprites mixed in.
 * HOW: The ground is on the main screen and the sprites with the star on the sub screen, which is added at
 * half strength where both are. The second window is as wide as the line.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelSetRegisters(void)
{
    enum { MODE_7 = 7, GROUND = 0x01, SPRITES = 0x10, SHOW_INSIDE = 0x03, BLACK = 0xE0 };

    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(OBSEL, 0x82);
    wr8(OAMADDL, 0);
    wr8(OAMADDH, 0);
    wr8(BGMODE, MODE_7);
    wr8(MOSAIC, 0);
    wr8(BG1SC, 0x48);
    wr8(BG12NBA, 0);
    wr8(BG34NBA, 0);
    wr8(W12SEL, SHOW_INSIDE);
    wr8(W34SEL, 0);
    wr8(WOBJSEL, 0);
    wr8(WH0, 0);
    wr8(WH1, 0xFF);
    wr8(WH2, 0);
    wr8(WH3, 0xFF);
    wr8(WBGLOG, 0);
    wr8(WOBJLOG, 0);
    wr8(TM, GROUND);
    wr8(TS, SPRITES);
    wr8(TMW, GROUND);
    wr8(TSW, SPRITES);
    wr8(CGWSEL, 0x22);
    wr8(CGADSUB, 0x41);
    wr8(COLDATA, BLACK);
    wr8(SETINI, 0);
    wr8(WRIO, 0xFF);
    wr8(HTIMEL, 0);
    wr8(HTIMEH, 0);
    wr8(VTIMEL, 0);
}

/* The widths of one quarter of a circle, line by line from the middle, in whole dots. Two numbers of 8 bits
   and 8 bits of fraction run against each other, as a turning point does: the one is the width, the other
   the height. */
static void make_quarter_circle(void)
{
    u16 v;

    wr16(WRDIVL, 0x0100);
    wr8(WRDIVB, rd8(effect_scratch_byte));
    wr8(WRMPYA, rd8(RDDIVL));
    wr8(tunnel_dot_across + 1, rd8(effect_scratch_byte));
    wr8(tunnel_dot_across, 0x80);
    wr8(tunnel_dot_down, 0);
    wr8(tunnel_dot_down + 1, 0);
    for (;;) {
        u8 height = rd8(tunnel_dot_down + 1);

        wr8(WRMPYB, height);
        v = rd16(tunnel_dot_across);
        v -= rd16(RDMPYL);
        wr16(tunnel_dot_across, v);
        if (v & 0x8000) {
            return;
        }
        wr16(round_window_widths + height, W(LO(v), HI(v)));
        wr8(WRMPYB, rd8(tunnel_dot_across + 1));
        v = rd16(tunnel_dot_down);
        v += rd16(RDMPYL);
        wr16(tunnel_dot_down, v);
    }
}

/* One line's two edges, a width to the left and to the right of the middle. True when the left one had to
   stop at the picture's border. */
static bool put_edges(u8 middle, u8 line)
{
    u8 width = rd8(round_window_widths + line);
    bool stopped = middle < width;
    u16 right;

    wr8(WMDATA, stopped ? 0 : (u8)(middle - width));
    right = (u16)(middle + rd8(round_window_widths + line));
    wr8(WMDATA, right > 0xFF ? 0xFF : (u8)right);
    return stopped;
}

/*
 * @routine FD:EB8B FieldTunnelRoundWindow
 * WHAT IT DOES: Works out the round window's left and right edge for every line of the next frame.
 * HOW: Goes to the list that is not shown. A radius of 0 gives lines without a window all the way down.
 * Else the widths of a quarter of a circle are made with the divider and the multiplier; the lines above
 * the circle get no window, then the widths are taken from the top to the middle and back down, and the
 * rest gets none again.
 * WAITS: no.
 * Entry: the accumulator, whose high byte only matters for a radius of 0 (it is 0). Exit: the accumulator,
 * of which only the high byte means anything: 5 when a left edge had to stop at the border in the upper
 * half, else 0.
 */
u16 FieldTunnelRoundWindow(u16 a)
{
    u8 middle, line, lines, high = 0;

    wr8(MIDDLE_ACROSS, 0x80);
    wr8(MIDDLE_LINE, 0x80);
    inc8(WINDOW_TURN);
    wr16(WMADDL, rd8(WINDOW_TURN) & 0x01 ? PTR(round_window_two) : PTR(round_window_one));
    wr8(WMADDH, TABLES_BANK);
    lines = rd8(RADIUS);
    wr8(effect_scratch_byte, lines);
    if (lines == 0) {
        FieldTunnelEmptyLines_x16(W(HI(a), 0xFF));
        return W(HI(a), 0xFF);
    }
    make_quarter_circle();
    line = rd8(MIDDLE_LINE);
    lines = rd8(effect_scratch_byte);
    if (line >= lines) {
        FieldTunnelEmptyLines((u8)(line - lines));
    }
    middle = rd8(MIDDLE_ACROSS);
    line = rd8(effect_scratch_byte);
    if (line >= rd8(MIDDLE_LINE)) {
        line = rd8(MIDDLE_LINE);
    }
    line--;
    do {
        if (put_edges(middle, line)) {
            high = 5;
        }
    } while (--line != 0);
    middle = rd8(MIDDLE_ACROSS);
    lines = rd8(effect_scratch_byte);
    line = rd8(MIDDLE_LINE);
    if (line == 0xFF) {
        return W(high, 0);
    }
    line = (u8)(line + rd8(effect_scratch_byte));
    if (line == 0xFF) {
        lines = (u8)(0xFF - rd8(MIDDLE_LINE));
    }
    wr8(effect_pointer, lines);
    line = rd8(effect_zero);
    do {
        (void)put_edges(middle, line);
        line++;
    } while (line != rd8(effect_pointer));
    lines = (u8)-rd8(effect_scratch_byte);
    lines = (u8)(lines - rd8(MIDDLE_LINE));
    FieldTunnelEmptyLines(lines);
    return W(high, 0);
}

/* A left edge to the right of the right one: no window on these lines. */
static void put_empty_lines(u16 lines)
{
    if (lines == 0) {
        return;
    }
    do {
        wr8(WMDATA, 0xFF);
        wr8(WMDATA, 0);
    } while (--lines != 0);
}

/*
 * @routine FD:EC80 FieldTunnelEmptyLines
 * WHAT IT DOES: Writes so many lines without a window to the list of edges.
 * HOW: The left edge is 255 and the right one 0. Entered with a 16-bit index register it counts
 * with the whole accumulator.
 * WAITS: no.
 * Entry: the number of lines; the other form takes 16 bits of it. Exit: nothing.
 */
void FieldTunnelEmptyLines(u8 lines)
{
    put_empty_lines(lines);
}

void FieldTunnelEmptyLines_x16(u16 lines)
{
    put_empty_lines(lines);
}

/*
 * @routine FD:EC91 FieldTunnelSendStar
 * WHAT IT DOES: Copies the star's tiles from work RAM into video memory.
 * HOW: 8 KB through channel 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelSendStar(void)
{
    enum { STAR_TILES = 0x4000 };

    wr8(VMAIN, 0x80);
    wr8(MDMAEN, 0);
    wr8(DMAP0, 0x41);
    wr8(BBAD0, LO(VMDATAL));
    wr8(A1B0, BANK(tunnel_star_tiles));
    wr16(A1T0L, PTR(tunnel_star_tiles));
    wr16(DAS0L, 0x2000);
    wr16(VMADDL, STAR_TILES);
    wr8(MDMAEN, CHANNEL_0);
}

/*
 * @routine FD:ECC0 FieldTunnelClearStar
 * WHAT IT DOES: Clears the 8 KB of work RAM that the star is drawn in.
 * HOW: Through the port of work RAM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelClearStar(void)
{
    u16 left;

    set_port(tunnel_star_tiles);
    for (left = 0x2000; left != 0; left--) {
        wr8(WMDATA, 0);
    }
}

/* The dot in one of a tile's four bit planes: the next bit of the colour sets it or clears it. */
static void put_dot_bit(u32 plane, u16 dot)
{
    u8 colour = rd8(effect_scratch_byte);
    u8 dots;

    wr8(effect_scratch_byte, colour >> 1);
    dots = rd8(plane);
    if (colour & 0x01) {
        dots |= rd8(DOT_SET + dot);
    } else {
        dots &= rd8(DOT_CLEAR + dot);
    }
    wr8(plane, dots);
}

/*
 * @routine FD:ECD5 FieldTunnelStarDot
 * WHAT IT DOES: Draws one dot of the star.
 * HOW: From the dot's place across and down comes the tile, 16 tiles a row, and the line in it; the four
 * bits of the colour go into the tile's four bit planes.
 * WAITS: no.
 * Entry: the colour in the accumulator's low byte; its high byte is added to the place (it is 0). Exit:
 * nothing.
 */
void FieldTunnelStarDot(u16 a)
{
    u16 at, dot;

    wr8(effect_scratch_byte, LO(a));
    wr8(effect_pointer, (u8)((rd8(tunnel_dot_down + 1) & 0x07) << 1));
    wr8(effect_pointer + 1, 0);
    at = W((rd8(tunnel_dot_down + 1) & 0xF8) >> 2, HI(a));
    at += rd16(effect_pointer);
    wr16(effect_pointer, at);
    at = (u16)((rd8(tunnel_dot_across + 1) & 0xF8) << 2);
    at += rd16(effect_pointer);
    dot = rd8(tunnel_dot_across + 1) & 0x07;
    put_dot_bit(tunnel_star_tiles + at, dot);
    put_dot_bit(tunnel_star_tiles + 1 + at, dot);
    put_dot_bit(tunnel_star_tiles + 16 + at, dot);
    put_dot_bit(tunnel_star_tiles + 17 + at, dot);
}

/* One channel that writes registers line by line, its table and its values in the tunnel's bank. */
static void set_line_channel(u8 channel, u8 how, u8 reg, u16 table)
{
    u16 offset = (u16)(channel << 4);

    wr8(DMAP0 + offset, how);
    wr8(BBAD0 + offset, reg);
    wr16(A1T0L + offset, table);
    wr8(A1B0 + offset, TABLES_BANK);
    wr8(DASB0 + offset, TABLES_BANK);
}

/* How much the ground is made smaller on a line: the farther from the middle, the nearer it is. Leaves the
   divider at work. */
static void divide_by_distance(u8 line)
{
    enum { NEARNESS = 0xE0, FARTHEST = 0xF0 };
    u8 near;

    if (line & 0x80) {
        line ^= 0xFF;
    }
    wr8(WRMPYA, (u8)(line << 1));
    wr8(WRMPYB, NEARNESS);
    wr8(effect_scratch_byte, rd8(RDMPYH));
    near = rd8(effect_scratch_byte);
    wr8(WRDIVB, (u8)(FARTHEST - near));
}

/*
 * @routine FD:ED89 FieldTunnelMakeLines
 * WHAT IT DOES: Sets up the five channels that change registers line by line during the flight, and works
 * out how big the ground is on each line, so that it runs away toward the middle.
 * HOW: Tables for the matrix's first row, its second row, its centre, the scroll position and the window.
 * The matrix values are 256 lines of two words each. The size is 65535 divided by a number that shrinks
 * from the top and bottom toward the middle line. The lists are read from their 17th line on. The original
 * loads a factor of the multiplier that the routine it then calls writes over.
 * WAITS: no.
 * Entry: nothing. Exit: the accumulator as the last sum left it: only the high byte means anything.
 */
u16 FieldTunnelMakeLines(void)
{
    enum { LINES = 256, EACH_LINE = 0xF0, SAME_LINES = 0x70, LINE_BYTES = 4 };
    u16 line, a = 0;

    set_line_channel(1, 0x43, LO(M7A), PTR(tunnel_row_1_lines));
    set_line_channel(2, 0x43, LO(M7C), PTR(tunnel_row_2_lines));
    set_line_channel(3, 0x43, LO(M7X), PTR(tunnel_centre_lines));
    set_line_channel(4, 0x43, LO(BG1HOFS), PTR(tunnel_scroll_lines));
    set_line_channel(5, 0x41, LO(WH0), PTR(tunnel_window_lines));
    wr8(tunnel_row_1_lines, EACH_LINE);
    wr8(tunnel_row_1_lines_lower, EACH_LINE);
    wr8(tunnel_row_2_lines, EACH_LINE);
    wr8(tunnel_row_2_lines_lower, EACH_LINE);
    wr8(tunnel_window_lines, EACH_LINE);
    wr8(tunnel_window_lines_lower, EACH_LINE);
    wr8(tunnel_centre_lines, SAME_LINES);
    wr8(tunnel_centre_lines_lower, SAME_LINES);
    wr8(tunnel_scroll_lines, SAME_LINES);
    wr8(tunnel_scroll_lines_lower, SAME_LINES);
    wr8(tunnel_row_1_end, 0);
    wr8(tunnel_row_2_end, 0);
    wr8(tunnel_centre_end, 0);
    wr8(tunnel_scroll_end, 0);
    wr8(tunnel_window_lines_end, 0);
    wr16(tunnel_row_1_upper, PTR(tunnel_row_1_values + 16 * LINE_BYTES));
    wr16(tunnel_row_1_lower, PTR(tunnel_row_1_values + 128 * LINE_BYTES));
    wr16(tunnel_row_2_upper, PTR(tunnel_row_2_values + 16 * LINE_BYTES));
    wr16(tunnel_row_2_lower, PTR(tunnel_row_2_values + 128 * LINE_BYTES));
    wr16(tunnel_centre_upper_at, PTR(tunnel_centre_upper));
    wr16(tunnel_centre_lower_at, PTR(tunnel_centre_lower));
    wr16(tunnel_scroll_upper_at, PTR(tunnel_scroll_upper));
    wr16(tunnel_scroll_lower_at, PTR(tunnel_scroll_lower));
    wr16(tunnel_window_upper, PTR(round_window_one_shown));
    wr16(tunnel_window_lower, PTR(round_window_one_shown + 0xE0));
    set_port(tunnel_row_1_values);
    wr16(WRDIVL, 0xFFFF);
    line = rd16(effect_zero);
    do {
        divide_by_distance(LO(line));
        wr8(WRMPYA, rd8(RDDIVL));
        a = FieldTunnelLineSize(0xFF);
        wr8(WMDATA, 0);
        wr8(WMDATA, 0);
    } while (++line != LINES);
    set_port(tunnel_row_2_values);
    line = rd16(effect_zero);
    do {
        divide_by_distance(LO(line));
        wr8(WMDATA, 0);
        wr8(WMDATA, 0);
        a = FieldTunnelLineSize(0xFF);
    } while (++line != LINES);
    return a;
}

/*
 * @routine FD:EF23 FieldTunnelLineSize
 * WHAT IT DOES: Writes one matrix value of the tunnel's ground: the divider's outcome times a factor, by
 * 64.
 * HOW: Multiplies the two bytes of the quotient one after the other into 24 bits, shifts them down by six
 * and sends the low 16 bits through the port of work RAM.
 * WAITS: no.
 * Entry: the factor; the divider holds the quotient. Exit: in the accumulator's high byte the value's low
 * byte.
 */
u16 FieldTunnelLineSize(u8 factor)
{
    u16 v;
    u8 i;

    wr8(WRMPYA, factor);
    wr16(effect_scratch_end, rd16(RDDIVL));
    wr8(WRMPYB, rd8(effect_scratch_end));
    wr8(effect_scratch_word, 0);
    wr8(effect_scratch_word + 1, 0);
    wr16(effect_scratch_colour, rd16(RDMPYL));
    wr8(WRMPYB, rd8(effect_scratch_end + 1));
    v = rd16(effect_scratch_colour + 1);
    v += rd16(RDMPYL);
    wr16(effect_scratch_colour + 1, v);
    for (i = 0; i < 6; i++) {
        u16 upper = rd16(effect_scratch_word);

        wr16(effect_scratch_word, upper >> 1);
        v = rd16(effect_scratch_colour);
        wr16(effect_scratch_colour, (u16)(v >> 1 | (upper & 1) << 15));
    }
    v = rd16(effect_scratch_colour);
    wr8(WMDATA, LO(v));
    wr8(WMDATA, HI(v));
    return W(LO(v), 0);
}

/* A part of a colour as the ROM keeps it, 0 to 31, moved up to blue. */
static u16 as_blue(u16 part)
{
    return (u16)(W(LO(part), HI(part)) << 2);
}

static void send_colour(u16 colour)
{
    wr8(WMDATA, LO(colour));
    wr8(WMDATA, HI(colour));
}

/*
 * @routine FD:EF6F FieldTunnelMakeColours
 * WHAT IT DOES: Makes the tunnel's palette: 64 colours for the waves of the ground and 128 for the star.
 * HOW: The first 256 colours are cleared. The ground's are blue that swells and fades, with a list of red
 * added. The star's are 16 steps of blue that swell and fade, eight times over.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 FieldTunnelMakeColours(void)
{
    enum { PALETTE_BYTES = 0x0200, GROUND_COLOURS = 64, STAR_COLOURS = 128 };
    u16 left, at;

    set_port(screen_palettes);
    for (left = PALETTE_BYTES; left != 0; left--) {
        wr8(WMDATA, 0);
    }
    set_port(screen_palettes);
    wr16(effect_scratch_colour, rd16(effect_zero));
    for (left = GROUND_COLOURS; left != 0; left--) {
        u16 blue;

        at = (u16)((rd16(effect_scratch_colour) & (GROUND_COLOURS - 1)) << 1);
        wr16(effect_scratch_word, rd16(tunnel_ground_reds + at));
        at = (u16)((rd16(effect_scratch_colour) & (GROUND_COLOURS - 1)) << 1);
        blue = as_blue(rd16(tunnel_ground_blues + at));
        send_colour(blue | rd16(effect_scratch_word));
        inc16(effect_scratch_colour);
    }
    set_port(screen_palettes + 256);
    wr16(effect_scratch_colour, rd16(effect_zero));
    for (left = STAR_COLOURS; left != 0; left--) {
        at = (u16)((rd16(effect_scratch_colour) & 0x0F) << 1);
        send_colour(as_blue(rd16(tunnel_star_blues + at)));
        inc16(effect_scratch_colour);
    }
    return 0;
}

/* How strong a tint is at a place of the sine, times a shade of the list. The sine is read in bank 0. */
static u8 tint(u16 angle, u16 shade)
{
    wr8(WRMPYA, (u8)(rd8(AT(0x00, PTR(sine_table)) + angle) + 0x80));
    wr8(WRMPYB, rd8(tunnel_tint_shades + shade));
    return rd8(RDMPYH);
}

/*
 * @routine FD:F123 FieldTunnelTintGround
 * WHAT IT DOES: Lets the tint of the ground's bright waves change with the frames, between red and green.
 * HOW: For 32 colours, the red part is a shade times a sine of the frame's number, the green part the same
 * shade times the sine of the frame's number turned round. Blue stays.
 * WAITS: no.
 * Entry: the accumulator, whose high byte goes into the first place in the sine (it is 0). Exit: 0.
 */
u16 FieldTunnelTintGround(u16 a)
{
    u16 at = rd16(effect_zero);
    u8 high = HI(a);

    do {
        u16 v;

        wr8(effect_scratch_word, tint(W(high, rd8(tunnel_frame)), at));
        wr8(effect_scratch_word + 1, 0);
        v = tint(W(high, ~rd8(tunnel_frame)), at);
        v = W(v, high) >> 3;
        v |= rd16(effect_scratch_word);
        wr16(effect_scratch_word, v);
        v = rd16(screen_palettes + 32 + at) & 0x7C00;
        v |= rd16(effect_scratch_word);
        wr16(screen_palettes + 32 + at, v);
        high = 0;
        at += 2;
    } while (at != 0x40);
    return 0;
}

/*
 * @routine FD:F1C1 FieldTunnelSendGround
 * WHAT IT DOES: Copies the map of the tunnel's ground into video memory.
 * HOW: 128 by 128 tile numbers through channel 0, into the low bytes, which in mode 7 are the map.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelSendGround(void)
{
    wr8(VMAIN, 0);
    wr8(MDMAEN, 0);
    wr8(DMAP0, 0x40);
    wr8(BBAD0, LO(VMDATAL));
    wr8(A1B0, BANK(story_progress));
    wr16(A1T0L, PTR(story_progress));
    wr16(VMADDL, rd16(effect_zero));
    wr16(DAS0L, 0x4000);
    wr8(MDMAEN, CHANNEL_0);
}

/*
 * @routine FD:F1ED FieldTunnelMakeGround
 * WHAT IT DOES: Builds the map of the tunnel's ground, 128 by 128 tiles.
 * HOW: The same 64 rows twice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelMakeGround(void)
{
    set_port(story_progress);
    FieldTunnelGroundRows();
    FieldTunnelGroundRows();
}

/*
 * @routine FD:F204 FieldTunnelGroundRows
 * WHAT IT DOES: Writes 64 rows of the ground: slanting bands that swing from side to side.
 * HOW: Each row counts through 128 colour numbers from a start that follows a sine. Every fourth entry of
 * the sine is taken.
 * WAITS: no.
 * Entry: the port of work RAM set to the place. Exit: nothing.
 */
void FieldTunnelGroundRows(void)
{
    enum { COLUMNS = 128 };
    u16 angle;

    for (angle = 0; angle < 0x100; angle += 4) {
        u8 colour = (u8)(rd8(sine_table + angle) + 0x80) >> 1;
        u8 left;

        for (left = COLUMNS; left != 0; left--) {
            colour &= 0x7F;
            wr8(WMDATA, colour);
            colour++;
        }
    }
}

/*
 * @routine FD:F222 FieldTunnelSendSprites
 * WHAT IT DOES: Copies the list of sprites to the picture.
 * HOW: 544 bytes through channel 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelSendSprites(void)
{
    wr8(OAMADDL, 0);
    wr8(MDMAEN, 0);
    wr8(DMAP0, 0x40);
    wr8(BBAD0, LO(OAMDATA));
    wr16(A1T0L, PTR(sprite_table));
    wr8(A1B0, 0);
    wr8(DASB0, 0);
    wr16(DAS0L, 0x0220);
    wr8(MDMAEN, CHANNEL_0);
}

/*
 * @routine FD:F24C FieldTunnelHideSprites
 * WHAT IT DOES: Moves all sprites out of the picture.
 * HOW: Line 240 for each of the 128, and for each the high bit of its place across set. From the last one
 * down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelHideSprites(void)
{
    u16 at;

    for (at = 0x0200; at != 0; at -= 4) {
        wr8(sprite_table - 3 + at, 0xF0);
    }
    for (at = 0x20; at != 0; at--) {
        wr8(sprite_high_table - 1 + at, 0x55);
    }
}

/*
 * @routine FD:F266 FieldTunnelSendColours
 * WHAT IT DOES: Copies the tunnel's palette to the picture.
 * HOW: 256 colours through channel 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelSendColours(void)
{
    wr8(CGADD, 0);
    wr8(MDMAEN, 0);
    wr8(DMAP0, 0x42);
    wr8(BBAD0, LO(CGDATA));
    wr16(A1T0L, PTR(screen_palettes));
    wr8(A1B0, BANK(screen_palettes));
    wr8(DASB0, BANK(screen_palettes));
    wr16(DAS0L, 0x0200);
    wr8(MDMAEN, CHANNEL_0);
}
