/*
 * A flight through a tunnel of light. Event scripts call it with the scene commands $80 to $83, in place of
 * a scene of the packed program: three lengths, and one that flickers. A floor and a ceiling of coloured
 * waves rush by in mode 7 and a star of rays stands in the middle. At the start a round hole opens on it;
 * at the end a dark disc grows from the middle until nothing is left.
 */
#include "ct.h"

enum {
    SHOW_INSIDE = 0x03,      /* the ground shows inside the round window only */
    SHOW_ALL = 0x00,
    SHOW_OUTSIDE = 0x02,
    SHOW_NOTHING = 0x08,     /* the second window, as wide as the line, covers it */
    GROW_FRAMES = 32         /* the round window takes so many frames to grow */
};

/* The field's moving colours stand still during the flight: the tunnel keeps other things in their slots. */
enum {
    RADIUS = palette_slot_step,       /* of the round window */
    WINDOW_TURN = palette_slot_clock,  /* bit 0: which list of the window's edges is being made */
    DOT_SET = palette_slot_frames,      /* for each of a line's eight dots the bit, and the byte without it */
    DOT_CLEAR = palette_slots_rest + 1,
    FLICKER_CLOCK = palette_slots_rest + 9,
    FLICKER_STEP = palette_slots_rest + 10
};

/* The brightness flickers, more than one entry of its list in two frames. */
static u16 flicker(u16 a)
{
    u16 step, at;
    u8 brightness;

    step = rd8(FLICKER_CLOCK);
    step += 0x98;
    wr8(FLICKER_CLOCK, LO(step));
    at = (u8)(rd8(FLICKER_STEP) + HI(step)) & 0x1F;
    wr8(FLICKER_STEP, LO(at));
    brightness = rd8(tunnel_flicker_levels + W(HI(a), at));
    wr8(INIDISP, brightness);
    return W(HI(a), brightness);
}

/* The round window grows: its radius for this frame. */
static void set_window_size(u16 a)
{
    u8 step = rd8(tunnel_frame) & (GROW_FRAMES - 1);

    wr8(RADIUS, rd8(tunnel_window_sizes + W(HI(a), step)));
}

/* The whole flight: the frames when the dark disc begins to grow, when all is dark, and the last one. */
static void fly(u16 closing, u16 dark, u16 last, bool flickers)
{
    u16 frame, a;
    u8 window;

    a = FieldTunnelStart();
    if (flickers) {
        wr8(FLICKER_CLOCK, 0);
        wr8(FLICKER_STEP, 0);
    }
    do {
        FieldTunnelNextFrame();
        if (flickers) {
            a = flicker(a);
        }
        a = FieldTunnelMove(a);
        frame = rd16(tunnel_frame);
        if (frame < GROW_FRAMES) {
            set_window_size(a);
            window = SHOW_INSIDE;
        } else if (frame < closing) {
            wr8(RADIUS, 0);
            window = SHOW_ALL;
        } else if (frame < dark) {
            set_window_size(a);
            window = SHOW_OUTSIDE;
        } else {
            wr8(RADIUS, 0);
            window = SHOW_NOTHING;
        }
        wr8(W12SEL, window);
        a = FieldTunnelRoundWindow(W(HI(a), window));
        a = FieldTunnelTintGround(a);
    } while (rd16(tunnel_frame) != last);
    FieldTunnelScreenOff();
    FieldTunnelGiveBackRam();
    FieldEnter();
}

/*
 * @routine FD:DA00 FieldTunnelLong
 * WHAT IT DOES: Shows the flight through the tunnel at its full length, 768 frames, and goes on with the
 * field.
 * HOW: The round hole opens in the first 32 frames; the dark disc grows from frame 672 to 704. Each frame
 * the ground moves, the star's colours turn, the window's edges are worked out and the waves' tint changes.
 * The list of sizes has 31 entries, so the last of 32 frames takes the byte behind it, which is 0. At the
 * end the work RAM that was put aside comes back and the field's program starts over where it goes on after
 * a scene.
 * WAITS: for each frame.
 * Entry: nothing. Exit: never returns.
 */
void FieldTunnelLong(void)
{
    fly(0x02A0, 0x02C0, 0x02FF, false);
}

/*
 * @routine FD:DA5F FieldTunnelMiddle
 * WHAT IT DOES: Shows a flight through the tunnel of 256 frames and goes on with the field.
 * HOW: As the long one; the dark disc grows from frame 160 to 192.
 * WAITS: for each frame.
 * Entry: nothing. Exit: never returns.
 */
void FieldTunnelMiddle(void)
{
    fly(0x00A0, 0x00C0, 0x00FF, false);
}

/*
 * @routine FD:DABE FieldTunnelShort
 * WHAT IT DOES: Shows a flight through the tunnel of 160 frames and goes on with the field.
 * HOW: As the long one; the dark disc grows from frame 64 to 96.
 * WAITS: for each frame.
 * Entry: nothing. Exit: never returns.
 */
void FieldTunnelShort(void)
{
    fly(0x0040, 0x0060, 0x009F, false);
}

/*
 * @routine FD:DB1D FieldTunnelFlickering
 * WHAT IT DOES: Shows the flight through the tunnel at its full length with a flickering picture, and goes
 * on with the field.
 * HOW: As the long one. The brightness goes round a list of 32, by a little more than half an entry a
 * frame.
 * WAITS: for each frame.
 * Entry: nothing. Exit: never returns.
 */
void FieldTunnelFlickering(void)
{
    fly(0x02A0, 0x02C0, 0x02FF, true);
}

/* One ray of the star, from the middle outward: its colour fades on the way, and the dots stop at the
   edge of a quarter picture. */
static void draw_ray(u16 angle, u8 high)
{
    u16 v;

    wr8(effect_scratch_end, rd8(sine_table + angle));
    wr8(effect_scratch_end + 1, 0);
    wr8(effect_scratch_size, rd8(sine_table + W(high, angle + 0x40)));
    wr8(effect_scratch_size + 1, 0);
    v = W(high, (angle + 0x40) << 4);
    wr8(effect_scratch_word, (u8)(rd8(sine_table + v) + 0x80) >> 3);
    wr8(effect_scratch_word + 1, 1);
    wr16(tunnel_dot_across, 0);
    wr16(tunnel_dot_down, 0);
    wr16(effect_scratch_colour, 0x0100);
    do {
        u8 colour = rd8(effect_scratch_colour + 1) & 0x0F;

        FieldTunnelStarDot(W(high, -colour));
        high = 0;
        v = rd16(effect_scratch_colour);
        v += rd16(effect_scratch_word);
        wr16(effect_scratch_colour, v);
        dec16(effect_scratch_word);
        if ((rd8(effect_scratch_colour + 1) & 0x0F) == 0) {
            inc8(effect_scratch_colour + 1);
        }
        v = rd16(tunnel_dot_across);
        v += rd16(effect_scratch_end);
        wr16(tunnel_dot_across, v);
        if (rd8(tunnel_dot_across + 1) & 0x80) {
            return;
        }
        v = rd16(tunnel_dot_down);
        v += rd16(effect_scratch_size);
        wr16(tunnel_dot_down, v);
    } while (!(rd8(tunnel_dot_down + 1) & 0x80));
}

/*
 * @routine FD:DB97 FieldTunnelStart
 * WHAT IT DOES: Makes everything ready for the flight through the tunnel and switches the picture on.
 * HOW: Dark picture, interrupts of its own, registers, then the first 512 bytes of the field's work RAM are
 * put aside. Each of the 256 tiles is filled with one colour, so that the map of the ground is a picture of
 * colour numbers. The star is drawn once, a quarter of it, as 65 rays in work RAM, and shown by sixteen
 * sprites turned four ways. Last come the window's edges for both frames and the line tables.
 * WAITS: for the vertical blank before the picture comes on.
 * Entry: nothing. Exit: the accumulator, of which only the high byte means anything.
 */
u16 FieldTunnelStart(void)
{
    enum { DOT_BITS = 8, COLOURS = 256, TILE_DOTS = 64, SPRITE_BYTES = 0x40, FOUR_LARGE = 0xAA, RAYS = 65 };
    u16 i, a;
    u8 dot;

    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    wr16(effect_zero, 0);
    FieldTunnelSetInterrupts();
    FieldTunnelSetRegisters();
    FieldTunnelKeepRam();
    i = rd16(effect_zero);
    do {
        wr8(DOT_SET + i, rd8(tunnel_dot_bits + i));
        wr8(DOT_CLEAR + i, rd8(tunnel_dot_masks + i));
    } while (++i != DOT_BITS);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0);
    for (i = 0; i < COLOURS; i++) {
        for (dot = 0; dot < TILE_DOTS; dot++) {
            wr8(VMDATAH, LO(i));
        }
    }
    FieldTunnelMakeGround();
    a = FieldTunnelMakeColours();
    FieldTunnelHideSprites();
    i = rd16(effect_zero);
    do {
        wr8(sprite_table + i, rd8(tunnel_star_sprites + i));
    } while (++i != SPRITE_BYTES);
    wr8(sprite_high_table, FOUR_LARGE);
    wr8(sprite_high_table + 1, FOUR_LARGE);
    wr8(sprite_high_table + 2, FOUR_LARGE);
    wr8(sprite_high_table + 3, FOUR_LARGE);
    FieldTunnelSendGround();
    FieldTunnelClearStar();
    for (i = 0; i < RAYS; i++) {
        draw_ray(i, i == 0 ? HI(a) : 0);
    }
    FieldTunnelSendStar();
    wr8(WINDOW_TURN, 0);
    wr8(RADIUS, 0);
    a = FieldTunnelRoundWindow(1);
    inc8(WINDOW_TURN);
    (void)FieldTunnelRoundWindow(a);
    a = FieldTunnelMakeLines();
    FieldTunnelScreenOn();
    wr8(tunnel_frame, 0);
    wr8(tunnel_frame + 1, 0);
    return a;
}

/*
 * @routine FD:DCBD FieldTunnelMove
 * WHAT IT DOES: Moves the ground of the tunnel for the present frame, and turns the star's colours.
 * HOW: The number of the frame, times four, is how far the ceiling has come; the floor gets the same turned
 * round. Each half has a centre in the middle of the picture and a scroll position, which the line tables
 * hand to the registers.
 * WAITS: no.
 * Entry: the accumulator, not used. Exit: 0.
 */
u16 FieldTunnelMove(u16 a)
{
    enum { CENTRE = 0x80, MIDDLE_LINE = 0x70, GROUND_DOTS = 0x01FF };
    u16 down;

    (void)a;
    wr8(tunnel_centre_upper, CENTRE);
    wr8(tunnel_centre_lower, CENTRE);
    wr8(tunnel_centre_upper + 1, 0);
    wr8(tunnel_centre_lower + 1, 0);
    wr8(tunnel_scroll_upper, 0);
    wr8(tunnel_scroll_upper + 1, 0);
    wr8(tunnel_scroll_lower, 0);
    wr8(tunnel_scroll_lower + 1, 0);
    down = (u16)(rd8(tunnel_frame) << 2) & GROUND_DOTS;
    wr16(tunnel_scroll_upper + 2, down);
    wr16(tunnel_centre_upper + 2, (u16)(down + MIDDLE_LINE));
    down = (u8)~rd8(tunnel_frame);
    down = (u16)((down << 2) - MIDDLE_LINE) & GROUND_DOTS;
    wr16(tunnel_scroll_lower + 2, down);
    wr16(tunnel_centre_lower + 2, (u16)(down + MIDDLE_LINE));
    return FieldTunnelTurnStar();
}

/*
 * @routine FD:DD1D FieldTunnelTurnGround
 * WHAT IT DOES: Turns the 64 colours of the tunnel's ground on by four, and then the star's. Nothing is
 * known to call it: the ground moves by its scroll position instead.
 * HOW: The first four colours after colour 0 are kept, the others move down, and the four go to the end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTunnelTurnGround(void)
{
    u16 at = rd16(effect_zero);

    wr16(effect_scratch_colour, rd16(window_colours));
    wr16(effect_scratch_word, rd16(window_colours + 2));
    wr16(effect_scratch_end, rd16(window_colours + 4));
    wr16(effect_scratch_size, rd16(window_colours + 6));
    do {
        wr16(window_colours + at, rd16(window_colours + 8 + at));
        at += 2;
    } while (at != 0x7A);
    wr16(place_colours + 88, rd16(effect_scratch_colour));
    wr16(place_colours + 90, rd16(effect_scratch_word));
    wr16(place_colours + 92, rd16(effect_scratch_end));
    wr16(place_colours + 94, rd16(effect_scratch_size));
    (void)FieldTunnelTurnStar();
}

/*
 * @routine FD:DD65 FieldTunnelTurnStar
 * WHAT IT DOES: Turns the star's 15 colours on by two, so that light runs along its rays.
 * HOW: The first two are kept, the others move down, and the two go to the end.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 FieldTunnelTurnStar(void)
{
    u16 at = rd16(effect_zero);

    wr16(effect_scratch_colour, rd16(object_colours));
    wr16(effect_scratch_word, rd16(object_colours + 2));
    do {
        wr16(object_colours + at, rd16(object_colours + 4 + at));
        at += 2;
    } while (at != 0x1A);
    wr16(object_colours + 26, rd16(effect_scratch_colour));
    wr16(object_colours + 28, rd16(effect_scratch_word));
    return 0;
}

/*
 * @routine FD:DE15 FieldTunnelVblank
 * WHAT IT DOES: The tunnel's work in the vertical blank: colours and sprites go to the picture, and the
 * frame counts.
 * HOW: The jump that every vertical blank takes through work RAM leads here during the flight. There are
 * two lists of the round window's edges; while one is worked out the line table points at the other.
 * Channels 1 to 5 then write the matrix, its centre, the scroll position and the window line by line.
 * WAITS: no.
 * Entry: from the interrupt; the original keeps all registers. Exit: nothing.
 */
void FieldTunnelVblank(void)
{
    enum { CHANNELS_1_TO_5 = 0x3E, FULL_BRIGHTNESS = 0x0F };
    u16 upper;

    (void)rd8(RDNMI);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, 0x80);
    FieldTunnelSendColours();
    FieldTunnelSendSprites();
    upper = rd8(WINDOW_TURN) & 0x01 ? PTR(round_window_two_shown) : PTR(round_window_one_shown);
    wr16(tunnel_window_upper, upper);
    wr16(tunnel_window_lower, (u16)(upper + 0xE0));
    wr16(tunnel_frame, (u16)(rd16(tunnel_frame) + 1));
    inc8(tunnel_frame_passed);
    wr8(HDMAEN, CHANNELS_1_TO_5);
    wr8(INIDISP, FULL_BRIGHTNESS);
}

/*
 * @routine FD:DE87 FieldTunnelIrq
 * WHAT IT DOES: The tunnel's timer interrupt: nothing. The tunnel does not switch the timer on.
 * HOW: The original keeps all registers and takes them back.
 * WAITS: no.
 * Entry: from the interrupt. Exit: nothing.
 */
void FieldTunnelIrq(void)
{
}

/*
 * @routine FD:FFE5 FieldTunnelFlickeringEntry
 * WHAT IT DOES: The bank's entry for the event scripts to the long flight with a flickering picture.
 * HOW: Goes straight on to it.
 * WAITS: as the flight does.
 * Entry: nothing. Exit: never returns.
 */
void FieldTunnelFlickeringEntry(void)
{
    FieldTunnelFlickering();
}

/*
 * @routine FD:FFE8 FieldTunnelShortEntry
 * WHAT IT DOES: The bank's entry for the event scripts to the short flight.
 * HOW: Goes straight on to it.
 * WAITS: as the flight does.
 * Entry: nothing. Exit: never returns.
 */
void FieldTunnelShortEntry(void)
{
    FieldTunnelShort();
}

/*
 * @routine FD:FFEB FieldTunnelMiddleEntry
 * WHAT IT DOES: The bank's entry for the event scripts to the flight of middle length.
 * HOW: Goes straight on to it.
 * WAITS: as the flight does.
 * Entry: nothing. Exit: never returns.
 */
void FieldTunnelMiddleEntry(void)
{
    FieldTunnelMiddle();
}

/*
 * @routine FD:FFF1 FieldTunnelLongEntry
 * WHAT IT DOES: The bank's entry for the event scripts to the long flight.
 * HOW: Goes straight on to it.
 * WAITS: as the flight does.
 * Entry: nothing. Exit: never returns.
 */
void FieldTunnelLongEntry(void)
{
    FieldTunnelLong();
}
