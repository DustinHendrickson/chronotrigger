/*
 * The interrupts of a battle: the one at the vertical blank and the one at a screen line. They share the work
 * of a frame: transfers and scripts at the blank, layout changes or the frame's thinking at the line.
 */
#include "ct.h"

enum {
    BLANK_AND_LINE = 0xA1,      /* both interrupts and the pads */
    BLANK_ONLY = 0x81,
    SCREEN_OFF = 0x80,
    SCRATCH_BYTES = 0x2B
};

/* One frame of the main program's time has gone by; a message on show has less left, and at its end the
   screen's layout goes back to the one without it. */
static void count_message(void)
{
    BattleGfxFieldColours();
    inc16(battle_frame_count);
    if (rd8(message_timed) == 0 || dec8(message_countdown) != 0) {
        return;
    }
    if (rd8(speech_shown) != 0) {
        wr8(speech_line, 0xFF);
    }
    wr8(speech_shown, 0);
    wr8(message_band_open, 0);
    wr8(message_timed, 0);
    inc8(load_line_tables);
}

/* Start stops the battle and lets it go on again, one change for each press. */
static void look_for_pause(void)
{
    enum { START = 0x10, DEMO = 0x20 };

    if (rd8(battle_frame_kind) == 1) {
        if ((rd8(kept_battle_setup_flags) & DEMO) != 0 || rd8(pause_locked) != 0) {
            wr8(battle_paused, 0);
        } else if ((rd8(JOY1H) & START) != 0) {
            if (rd8(pause_button_held) == 0) {
                wr8(battle_paused, (u8)(rd8(battle_paused) + 1) & 0x01);
                wr8(pause_button_held, 1);
            }
            return;
        }
    }
    wr8(pause_button_held, 0);
}

/* Left from the making of the game: while a battle is stopped, R lets it run and L runs it slowly. A byte in
   the ROM turns this on. */
static void look_for_slow_motion(void)
{
    enum { R = 0x10, L = 0x20 };
    u8 stopped;

    if (rd8(full_brightness_in_effects) == 0) {
        return;
    }
    if ((rd8(JOY1L) & R) != 0) {
        wr8(battle_paused, 0);
        wr8(pause_button_held, 0);
        return;
    }
    if (rd8(pause_button_held) == 0) {
        return;
    }
    inc8(slow_motion_count);
    stopped = rd8(slow_motion_count) & 0x03;
    if (stopped == 0) {
        stopped = ((rd8(JOY1L) & L) ^ L) >> 5;
    }
    wr8(battle_paused, stopped);
}

/*
 * @routine D1:E77C BattleGfxBlankInterrupt
 * WHAT IT DOES: The vertical blank's interrupt during a battle: sends the frame's picture, counts frames and
 * messages, and looks whether Start stops the battle.
 * HOW: A mark keeps it from running into itself: if the last one, or the line interrupt, is still at work, it
 * only turns the line tables off. The scratch bytes of the main program are put aside and brought back. The
 * layers' scroll places are copied for the frame. The transfers and scripts are one routine, by the stage the
 * battle's screen is in. A stopped battle counts no frames. The sums that the main program had begun in the
 * multiplier are begun again.
 * WAITS: no.
 * Entry: nothing; registers are kept. Exit: nothing.
 */
void BattleGfxBlankInterrupt(void)
{
    wr8(HDMAEN, 0);
    (void)rd8(RDNMI);
    wr8(NMITIMEN, BLANK_AND_LINE);
    if (rd8(battle_interrupt_busy) != 0) {
        return;
    }
    inc8(battle_interrupt_busy);
    move_up(interrupt_kept_scratch, gfx_scratch_00, SCRATCH_BYTES);
    wr16(screen_layers_sent, rd16(screen_layers));
    wr16(window_layers_sent, rd16(window_layers));
    wr16(colour_math_sent, rd16(colour_math));
    wr16(fixed_colour_sent, rd16(fixed_colour_now));
    wr8(HDMAEN, 0);
    (void)rd8(STAT78);
    wr8(INIDISP, SCREEN_OFF);
    wr8(VMAIN, 0x80);
    BattleGfxFrameByKind(SCREEN_OFF, LO(PTR(interrupt_kept_scratch) + SCRATCH_BYTES));
    if (rd8(battle_paused) == 0) {
        count_message();
    }
    look_for_pause();
    BattleGfxRestoreSums();
    look_for_slow_motion();
    move_up(gfx_scratch_00, interrupt_kept_scratch, SCRATCH_BYTES);
    wr8(battle_interrupt_busy, 0);
    wr8(frame_wait_mark, 0);
}

/* A scroll register takes its two bytes one after the other. */
static void set_scroll(u32 reg, u32 place)
{
    wr8(reg, rd8(place));
    wr8(reg, rd8(place + 1));
}

/*
 * @routine D1:F4C0 BattleGfxLeavingInterrupt
 * WHAT IT DOES: The vertical blank's interrupt while a battle is being left: sends sprites, sets brightness
 * and scroll places, and goes on with the sound.
 * HOW: The line tables' channels come from the field's routine. It runs with the data bank of what it
 * interrupts, work RAM, and does not mind it everywhere: the channels and what should send the colours land
 * in work RAM and not in the registers, a slip in the original.
 * WAITS: no.
 * Entry: nothing; registers are kept. Exit: nothing.
 */
void BattleGfxLeavingInterrupt(void)
{
    wr8(HDMAEN, 0);
    (void)rd8(RDNMI);
    wr8(NMITIMEN, BLANK_AND_LINE);
    wr8(screen_scratch + 2, 0);
    BattleGfxSendColours(0x7E);
    wr8(stray_hdma_byte, FieldEnterLineTables());
    wr8(INIDISP, rd8(screen_scratch));
    set_scroll(BG1HOFS, field_scroll_places);
    set_scroll(BG1VOFS, field_scroll_places + 2);
    set_scroll(BG2HOFS, field_scroll_places + 4);
    set_scroll(BG2VOFS, field_scroll_places + 6);
    set_scroll(BG3HOFS, field_scroll_places + 8);
    set_scroll(BG3VOFS, field_scroll_places + 10);
    BattleGfxFieldColours();
    FieldMoveColoursEntry();
}

/*
 * @routine D1:FE4C BattleGfxChangeLayout
 * WHAT IT DOES: Gives the screen the line tables of another layout when one is asked for, or when the
 * picture's other tile map comes on.
 * HOW: The layout's number is the sum of its base, which tile map is on, and whether a message is shown.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: nothing.
 */
void BattleGfxChangeLayout(u16 a)
{
    u8 shown = rd8(window_layout);

    if (shown != rd8(window_layout_shown)) {
        wr8(window_layout_shown, shown);
    } else if (rd8(load_line_tables) == 0) {
        return;
    }
    shown = rd8(screen_layout);
    shown = (u8)(shown + rd8(window_layout_shown));
    shown = (u8)(shown + rd8(message_band_open));
    BattleGfxLoadLineTables((u16)((a & 0xFF00) | shown));
    wr8(load_line_tables, 0);
}

/*
 * @routine D1:FE71 BattleGfxRestoreSums
 * WHAT IT DOES: Begins the hardware's sum again that an interrupt may have spoiled for the main program.
 * HOW: The main program notes the numbers of its multiplication or division, and which of the two it is.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxRestoreSums(void)
{
    if (rd8(irq_kept_sum_divides) != 0) {
        wr8(WRDIVL, rd8(irq_kept_dividend));
        wr8(WRDIVH, rd8(irq_kept_dividend + 1));
        wr8(WRDIVB, rd8(irq_kept_divisor));
    } else {
        wr8(WRMPYA, rd8(irq_kept_factor_a));
        wr8(WRMPYB, rd8(irq_kept_factor_b));
    }
}

/*
 * @routine D1:FE97 BattleGfxLineInterrupt
 * WHAT IT DOES: The line interrupt of a battle, below the picture: turns the screen off early, and then on
 * even frames changes the layout if one is asked for, on odd frames runs a frame of the battle's figures.
 * HOW: The work is shared out so that neither frame takes too long. A stopped battle does not run the
 * figures. The mark that keeps the vertical blank's interrupt from starting is set meanwhile.
 * WAITS: for the end of the line it began in.
 * Entry: nothing; registers are kept. Exit: nothing.
 */
void BattleGfxLineInterrupt(void)
{
    enum { IN_LINE_BLANK = 0x40 };

    inc8(battle_interrupt_busy);
    (void)rd8(TIMEUP);
    wr8(NMITIMEN, BLANK_ONLY);
    wr8(HDMAEN, 0);
    while ((rd8(HVBJOY) & IN_LINE_BLANK) == 0) {
    }
    wr8(INIDISP, SCREEN_OFF);
    if ((rd8(battle_frame_count) & 0x01) == 0) {
        BattleGfxChangeLayout(0);
    } else if (rd8(battle_paused) == 0) {
        FieldMoveTilesEntry();
    }
    BattleGfxRestoreSums();
    wr8(battle_interrupt_busy, 0);
}
